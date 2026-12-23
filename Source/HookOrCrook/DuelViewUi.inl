    // El duelo como acercamiento a la mesa (22/12/2026, pedido del usuario). La cámara 3D se acerca, quien ataca y quien se
    // defiende se deslizan a los lados detrás del borde, la bala queda en el centro y cada carta jugada cae a su lado.
    // Lo comparten la ventana de defensa (MomentsUi) y el duelo de espectador (SpectatorUi), que solo aportan su panel.
    // Solo presentación: observa la pila y el registro del duelo; no decide nada.
    struct FDuelCard
    {
        int32 Serial=0,Actor=0,Card=0,State=0; // 0 pendiente, 1 resuelta, 2 cancelada
        FVector2D From=FVector2D::ZeroVector,Pos=FVector2D::ZeroVector;double Born=-100,Changed=-100;
    };
    TArray<FDuelCard> DuelRow;
    float DuelZoom=0,DuelHold=0,DuelBulletW=520;
    FVector2D DuelBulletPos=FVector2D(1920,850);
    int32 DuelDef=INDEX_NONE,DuelAtt=INDEX_NONE,DuelBullet=0,DuelRowTarget=INDEX_NONE,DuelEventSeen=0,DuelRowTurn=INDEX_NONE;
    float DuelSide[6]={},DuelIn[6]={};
    FString DuelTitleText,DuelKicker,DuelOutcome;
    int32 DuelOutcomePlayer=INDEX_NONE;double DuelOutcomeAt=-100;
    static constexpr float DuelZoomIn=.3f,DuelRowY=850.f,DuelFigureX=1310.f;
    static constexpr float DuelCardW=300.f,DuelCardH=424.f;
    FSlateRoundedBoxBrush CutVeilBrush{FLinearColor::White,18.f}; // gris de las cartas anuladas
    FSlateRoundedBoxBrush SealBrush{Hex(TEXT("2B2724"),.95f),10.f,Hex(TEXT("8D857C")),2.5f};
    FSlateRoundedBoxBrush SoftCircleBrush{FLinearColor::White,560.f};

    // --- Estado ---
    static float DuelSmooth(float T){T=FMath::Clamp(T,0.f,1.f);return T*T*(3-2*T);}
    float DuelEase() const {return DuelSmooth(DuelZoom);}
    // Con @#$%! la mesa entera da un golpe de cámara (BlastAt lo marca SyncDuel; la explosión suena a los .18 s).
    float BlastPunch() const {const float T=BlastAge()-.18f;return T>0&&T<1?.05f*FMath::Exp(-T*5.f)*FMath::Abs(FMath::Cos(T*26.f)):0.f;}
    float DuelScale() const {return 1.f+DuelZoomIn*DuelEase()+BlastPunch();}
    // Con el acercamiento a medias ya no se dibujan los paneles de la mesa ni se atienden sus clics.
    bool DuelViewCovers() const {return DuelZoom>.35f&&bDuel&&MenuScreen==0;}
    // Punto de la mesa (diseño) tal como se ve con la cámara acercada, y la geometría equivalente para Slate.
    FVector2D DuelToScreen(FVector2D P) const {const FVector2D C(1920,1080);return C+(P-C)*DuelScale();}
    FGeometry TableGeometry(const FGeometry& G) const
    {
        const float Z=DuelScale();if(Z<=1.0001f)return G;
        return G.MakeChild(FVector2D(3840,2160),FSlateLayoutTransform(Z,FVector2D(1920,1080)*(1.f-Z)));
    }
    void ResetDuelRow(){DuelRow.Reset();DuelRowTarget=INDEX_NONE;}
    void ResetDuelView()
    {
        ResetDuelRow();DuelZoom=DuelHold=0;DuelDef=DuelAtt=INDEX_NONE;DuelOutcomeAt=-100;DuelEventSeen=Duel.EventSerial;
        for(int32 P=0;P<6;++P)DuelIn[P]=DuelSide[P]=0;
        if(Controller.IsValid())Controller->SetTableZoom(1.f);
    }
    // De dónde sale la carta de cada quien: la figura del duelo, tu mano o el sitio de un testigo.
    FVector2D DuelOrigin(int32 P) const
    {
        if(P==DuelDef&&P!=LocalPlayer)return FVector2D(1920+DuelFigureX,820);
        if(P==DuelAtt&&P!=LocalPlayer)return FVector2D(1920-DuelFigureX,820);
        return P==LocalPlayer?FVector2D(1920,1960):DuelToScreen(SeatCenter(P));
    }
    void TickDuelView(float Delta)
    {
        const bool Quick=DuelCamera==2,Flow=InDefenseFlow();
        const bool Wanted=DefenseMomentWanted()||SpectatorKeep();
        // Al terminar, la vista se queda un momento para leer la herida o el bloqueo.
        if(Wanted)DuelHold=Quick?.5f:1.1f;
        else if(!bDuel||Flow||BlastHolding()||TableAiming()||HandChoosing()||HasActionChoice()||InspectSlot!=INDEX_NONE||RevealHolding()
            ||Duel.Phase==EHookDuelPhase::Revealing||Duel.Phase==EHookDuelPhase::Finished)DuelHold=0;
        else DuelHold=FMath::Max(0.f,DuelHold-Delta);
        const bool Open=Wanted||DuelHold>0;bDuelOpen=Open;
        DuelZoom=FMath::Clamp(DuelZoom+(Open?1.f:-1.f)*Delta/(Quick?.25f:.5f),0.f,1.f);
        if(Flow)
        {
            DuelDef=Duel.Target;DuelAtt=SpectatorAttacker;DuelBullet=FMath::Clamp(Duel.BulletType,0,9);
            DuelTitleText=DuelDef==LocalPlayer?DefenseTitle():SpectatorTitle(DuelDef,DuelAtt);
            DuelKicker=FString::Printf(TEXT("TURNO %d · %s"),FMath::Max(1,Duel.Turn),DuelDef==LocalPlayer?TEXT("TE DEFIENDES"):DuelAtt!=LocalPlayer?TEXT("ESTÁS MIRANDO"):Duel.Active==LocalPlayer?TEXT("TU DISPARO"):TEXT("DESVÍAS LA BALA"));
        }
        for(int32 P=0;P<6;++P)
        {
            const bool Def=P==DuelDef,Att=P==DuelAtt&&!Def;const float Side=Def?1.f:-1.f;
            if(Def||Att)DuelSide[P]=DuelIn[P]<=0?Side:FMath::FInterpConstantTo(DuelSide[P],Side,Delta,Quick?8.f:4.5f);
            DuelIn[P]=FMath::Clamp(DuelIn[P]+(Open&&(Def||Att)?1.f:-1.f)*Delta/(Quick?.25f:.45f),0.f,1.f);
        }
        if(bDuel)ObserveDuelRow();
        LayoutDuelRow(Delta);
        if(!Controller.IsValid())return;
        Controller->SetTableZoom(DuelScale());
        const FVector2D Mid(1920,1080);
        Controller->RemoteDiscardFrom=DuelViewCovers()&&!DuelRow.IsEmpty()?FHookTableLayout::World(Mid+(DuelRow.Last().Pos-Mid)/DuelScale(),90):FVector(726,0,180);
    }
    // Cartas del duelo: entran al jugarse y el registro dice si se resolvieron o las canceló Outlawed.
    void ObserveDuelRow()
    {
        if(Duel.Phase==EHookDuelPhase::Revealing||Duel.Turn!=DuelRowTurn){if(Duel.Stack.IsEmpty()&&!HeldDiscards.IsEmpty())LaunchChain(true);ResetDuelRow();DuelRowTurn=Duel.Turn;}
        // Otro objetivo de la misma bala empieza con la mesa limpia; un desvío conserva la cadena de cartas.
        if(InDefenseFlow())
        {
            if(DuelRowTarget!=INDEX_NONE&&DuelRowTarget!=Duel.Target&&ShotSender()==INDEX_NONE){if(Duel.Stack.IsEmpty())LaunchChain(false);DuelRow.Reset();}
            DuelRowTarget=Duel.Target;
        }
        const bool Reaction=InDefenseFlow()||(Duel.Phase==EHookDuelPhase::Response&&Duel.WindowPhase==EHookDuelPhase::RevealResponse);
        if(Reaction)for(const auto& A:Duel.Stack)
        {
            if(DuelRow.ContainsByPredicate([&](const FDuelCard& C){return C.Serial==A.Serial;}))continue;
            FDuelCard C;C.Serial=A.Serial;C.Actor=A.Actor;C.Card=A.Card;C.From=DuelOrigin(A.Actor);C.Born=AnimationTime;C.Pos=FVector2D(-1,-1);DuelRow.Add(C);
        }
        for(int32 I=FMath::Max(0,Duel.Events.Num()-FMath::Max(0,Duel.EventSerial-DuelEventSeen));I<Duel.Events.Num();++I)
        {
            const auto& Ev=Duel.Events[I];const bool Done=Ev.Kind==TEXT("RESUELVE"),Cut=Ev.Kind==TEXT("CANCELADA");
            if(Done||Cut)for(int32 K=DuelRow.Num()-1;K>=0;--K)
                if(DuelRow[K].State==0&&Ev.Text==FHookActionCardInfo::ForId(DuelRow[K].Card).Name){DuelRow[K].State=Done?1:2;DuelRow[K].Changed=AnimationTime;break;}
            // "La bala ya no está dirigida…": la defensa se resolvió sin servir de nada.
            if(Ev.Kind==TEXT("SIN EFECTO"))for(int32 K=DuelRow.Num()-1;K>=0;--K)if(DuelRow[K].State==1){DuelRow[K].State=2;DuelRow[K].Changed=AnimationTime;break;}
        }
        DuelEventSeen=Duel.EventSerial;
        for(auto& C:DuelRow)if(C.State==0&&!Duel.Stack.ContainsByPredicate([&](const FHookLocalDuel::FActionEntry& A){return A.Serial==C.Serial;})){C.State=2;C.Changed=AnimationTime;}
        // Las anuladas se quedan en la cadena, en gris (pedido del usuario, 22/12/2026).
    }
    // La bala y las cartas, centradas en grupo: las cuatro últimas se ven bien y las anteriores asoman detrás.
    void LayoutDuelRow(float Delta)
    {
        const int32 N=DuelRow.Num();const float BulletW=N?400.f:520.f,Gap=56.f;
        TArray<float> Offsets;float X=0;for(int32 I=0;I<N;++I){if(I)X+=I<=N-4?40.f:224.f;Offsets.Add(X);}
        const float Total=BulletW+(N?Gap+DuelCardW+X:0.f),Left=1920-Total*.5f;
        const bool Snap=DuelZoom<=.02f||RevealCovering();const float Speed=Delta*9.f;
        auto Move=[&](FVector2D From,FVector2D To){return Snap?To:FMath::Lerp(From,To,FMath::Clamp(Speed,0.f,1.f));};
        DuelBulletPos=Move(DuelBulletPos,FVector2D(Left+BulletW*.5f,DuelRowY));
        DuelBulletW=Snap?BulletW:FMath::Lerp(DuelBulletW,BulletW,FMath::Clamp(Speed,0.f,1.f));
        for(int32 I=0;I<N;++I)
        {
            FDuelCard& C=DuelRow[I];const FVector2D To(Left+BulletW+Gap+DuelCardW*.5f+Offsets[I],DuelRowY+20);
            C.Pos=C.Pos.X<0?To:Move(C.Pos,To);
        }
    }

    // --- Figuras 3D (las coloca SyncRivalFigures) ---
    FRivalSeat DuelSeat(int32 P,FRivalSeat S) const
    {
        const float In=DuelSmooth(DuelIn[P]);if(In<=0)return S;
        FRivalSeat D;D.Cast=CastOf(P);D.Height=CastInfo(D.Cast).Height*.83f;
        D.CX=1920+DuelSide[P]*DuelFigureX/(1.f+DuelZoomIn);
        D.EdgeY=TableEdgeY(D.CX);D.Top=D.EdgeY-.645f*D.Height;
        // Tú no tienes sitio detrás de la mesa: entras desde fuera por tu lado.
        if(P==LocalPlayer){D.CX+=DuelSide[P]*1000*(1-In);D.Sort=8;return D;}
        S.CX=FMath::Lerp(S.CX,D.CX,In);S.Top=FMath::Lerp(S.Top,D.Top,In);S.Height=FMath::Lerp(S.Height,D.Height,In);S.Sort=In>.2f?8:S.Sort;
        return S;
    }
    // Ancho de la figura: quien se defiende mira a la izquierda; el giro pasa de canto, como un recorte de papel.
    float DuelMirror(int32 P) const
    {
        const float M=1.f-2.f*DuelSmooth(DuelIn[P])*FMath::Clamp(DuelSide[P]*.5f+.5f,0.f,1.f);
        return FMath::Abs(M)<.05f?(M<0?-.05f:.05f):M;
    }
    float DuelHitAge(int32 P) const {return DuelIn[P]>.5f&&WoundDelta[P]>0?float(AnimationTime-WoundChanged[P]):100.f;}

    // --- Outlawed: la carta que cancela se elige tocándola en la mesa, sin salir del duelo ---
    bool DuelPicking() const
    {
        return bDuel&&Duel.Phase==EHookDuelPhase::ActionChoice&&Duel.Choice==FHookLocalDuel::EChoice::CancelAction&&Duel.ChoiceActor==LocalPlayer
            &&InDefenseFlow()&&(Duel.Target==LocalPlayer||DuelCamera!=1);
    }
    int32 DuelPickAt(FVector2D P) const
    {
        if(!DuelPicking()||DuelZoom<.5f)return INDEX_NONE;
        for(int32 I=DuelRow.Num()-1;I>=0;--I)
        {
            const FDuelCard& C=DuelRow[I];const FVector2D H(DuelCardW*.5f,DuelCardH*.5f);
            if(FBox2D(C.Pos-H,C.Pos+H).IsInside(P))return Duel.ChoiceOptions.Contains(C.Serial)?C.Serial:INDEX_NONE;
        }
        return INDEX_NONE;
    }
    void DuelPick(int32 Serial){if(!Busy()&&DuelPicking()&&Duel.ChoiceOptions.Contains(Serial)&&Duel.ChooseAction(LocalPlayer,Serial)){State.Cancel();SyncDuel();}}
    void CancelDuelPick(){if(DuelPicking()&&Duel.CancelChoice(LocalPlayer)){State.Cancel();SyncDuel();}}

    // --- Textos ---
    FString DefenseTitle() const
    {
        const int32 Att=ShotAttacker();
        if(Duel.bSnakeDamage)return TEXT("¡Te muerde la serpiente!");
        if(!Duel.bSecondary&&Duel.Valid(ShotSender())&&Duel.Sender!=LocalPlayer)return FString::Printf(TEXT("¡%s te desvía el disparo!"),*Who(Duel.Sender));
        return Duel.Valid(Att)&&Att!=LocalPlayer?FString::Printf(TEXT("¡%s te dispara!"),*Who(Att)):FString(TEXT("¡Te alcanza el disparo!"));
    }
    void SetDuelOutcome(int32 P,const FString& Result)
    {
        if(Result.IsEmpty()||Result.StartsWith(TEXT("−")))return; // la herida ya se anuncia sola
        DuelOutcomePlayer=P;DuelOutcomeAt=AnimationTime;
        if(P!=LocalPlayer)DuelOutcome=Result==TEXT("sin daño")?TEXT("Sin daño"):FString(TEXT("¡"))+Result.Left(1).ToUpper()+Result.Mid(1)+TEXT("!");
        else DuelOutcome=Result==TEXT("bloqueó")?TEXT("¡Bloqueaste!"):Result==TEXT("esquivó")?TEXT("¡Esquivaste!"):Result==TEXT("desvió")?TEXT("¡Desviaste!"):TEXT("Sin daño");
    }

    // --- Dibujo ---
    void DuelShade(const FGeometry& G,FSlateWindowElementList& E,int32 L,const FBox2D& R,bool bVertical,float From,float To) const
    {
        TArray<FSlateGradientStop> Stops;const FVector2D S=R.GetSize();
        Stops.Add(FSlateGradientStop(FVector2D::ZeroVector,Hex(TEXT("0A0404"),From)));Stops.Add(FSlateGradientStop(S,Hex(TEXT("0A0404"),To)));
        FSlateDrawElement::MakeGradient(E,L,G.ToPaintGeometry(S,FSlateLayoutTransform(R.Min)),Stops,bVertical?Orient_Horizontal:Orient_Vertical,ESlateDrawEffect::None);
    }
    void DrawDuelScene(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        const float A=DuelEase();
        // La mesa sigue ahí; se oscurecen los bordes y un halo suave detrás de las cartas.
        DuelShade(G,E,L,FBox2D(FVector2D(0,0),FVector2D(3840,640)),true,.86f*A,0);
        DuelShade(G,E,L,FBox2D(FVector2D(0,1250),FVector2D(3840,2160)),true,0,.92f*A);
        DuelShade(G,E,L,FBox2D(FVector2D(0,0),FVector2D(420,2160)),false,.5f*A,0);
        DuelShade(G,E,L,FBox2D(FVector2D(3420,0),FVector2D(3840,2160)),false,0,.5f*A);
        for(int32 K=0;K<7;++K)
        {
            const FVector2D S=FVector2D(2500,1250)*(1.f-K*.09f);
            FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(S,FSlateLayoutTransform(FVector2D(1920,DuelRowY+10)-S*.5f)),&SoftCircleBrush,ESlateDrawEffect::None,Hex(TEXT("0A0404"),.09f*A));
        }
        const FSlateFontInfo KF=SpacedBarlow(41,700);const FVector2D KS=Measure(DuelKicker,KF);
        TextAt(G,E,L+2,DuelKicker,KF,FVector2D(1920-KS.X*.5f,66),Hex(TEXT("FF8A70"),A));
        float Px=156;FSlateFontInfo TF=Pirata(Px);while(Px>80&&Measure(DuelTitleText,TF).X>1900){Px-=4;TF=Pirata(Px);}
        GlowText(G,E,L+2,DuelTitleText,TF,1920,66+KS.Y+2,Hex(TEXT("FFF4DE")),Hex(TEXT("4A0D08")),9,Hex(TEXT("D8402A")),15,A);
        // Bala revelada (la textura lleva margen para el brillo: 768 → 928). Mientras llega volando la dibuja la escena.
        const bool BulletGone=!bChainBullet&&!InDefenseFlow(); // ya va camino de su pila
        if(!bRevealActive&&!BulletGone&&BulletFaceBrushes.IsValidIndex(DuelBullet)&&BulletFaceBrushes[DuelBullet].GetResourceObject())
        {
            const FVector2D S=FVector2D(928,1216)*(DuelBulletW/768.f)*(.8f+.2f*A);
            FSlateDrawElement::MakeBox(E,L+4,G.ToPaintGeometry(S,FSlateLayoutTransform(DuelBulletPos-S*.5f),FSlateRenderTransform(TQuat2<float>(FMath::DegreesToRadians(-3.f))),FVector2f(.5f,.5f)),&BulletFaceBrushes[DuelBullet],ESlateDrawEffect::None,FLinearColor(1,1,1,A));
        }
        const int32 First=FMath::Max(0,DuelRow.Num()-8);
        for(int32 I=First;I<DuelRow.Num();++I)DrawDuelCard(G,E,L+5+(I-First)*3,DuelRow[I],I+1<DuelRow.Num()?38.f:0.f,A);
        if(InDefenseFlow())
        {
            if(!DuelPicking()&&DuelDef==LocalPlayer&&(Duel.Phase==EHookDuelPhase::Defense||Duel.Phase==EHookDuelPhase::AwaitDefense||Duel.Phase==EHookDuelPhase::RevealResponse))DrawDefenseChips(G,E,L+5,A);
            else DrawSpectatorStatus(G,E,L+5,DuelDef,A);
        }
        if(DuelAtt!=DuelDef)DrawDuelPlate(G,E,L+5,DuelAtt,false,A);
        DrawDuelPlate(G,E,L+5,DuelDef,true,A);
        for(int32 P=0;P<Duel.PlayerCount;++P)
        {
            if(DuelIn[P]<.5f)continue;
            const float X=1920+DuelSide[P]*DuelFigureX,Age=float(AnimationTime-WoundChanged[P]),T=Age/1.4f;
            if(WoundDelta[P]&&Age>=0&&T<1)
            {
                const bool Hurt=WoundDelta[P]>0;const FString Text=FString::Printf(TEXT("%s%d"),Hurt?TEXT("−"):TEXT("+"),FMath::Abs(WoundDelta[P]));
                const float Pop=1.f+.5f*FMath::Max(0.f,1.f-Age/.18f);
                GlowText(G,E,L+29,Text,Pirata(290*Pop),X-DuelSide[P]*290,500-90*T,Hurt?Hex(TEXT("FFE3D6")):Hex(TEXT("8AF0B0")),Hurt?Hex(TEXT("8E1409")):Hex(TEXT("08301C")),16,Hurt?Hex(TEXT("FF3B2E")):Hex(TEXT("3FC97A")),20,A*FMath::Min(1.f,(1-T)*2.5f));
            }
        }
        const float OT=float(AnimationTime-DuelOutcomeAt)/1.5f;
        if(OT>=0&&OT<1&&Duel.Valid(DuelOutcomePlayer)&&DuelIn[DuelOutcomePlayer]>.2f)
            GlowText(G,E,L+29,DuelOutcome,Pirata(150),1920+DuelSide[DuelOutcomePlayer]*DuelFigureX,600-60*OT,Hex(TEXT("E6FAFD")),Hex(TEXT("08262C")),9,Hex(TEXT("4FB8C9")),18,A*FMath::Min(1.f,(1-OT)*2.5f));
        DrawTopButtons(G,E,L+8,false);
    }
    void DrawDuelCard(const FGeometry& G,FSlateWindowElementList& E,int32 L,const FDuelCard& C,float Cover,float A,float Size=1.f,bool bFocus=false,bool bName=true) const
    {
        const int32 Type=FMath::Clamp(C.Card/4,0,16);if(!HandBrushes.IsValidIndex(Type)||C.Pos.X<0)return;
        const float Age=float(AnimationTime-C.Born),Since=float(AnimationTime-C.Changed);
        // Vuela desde quien la juega y cae junto a la bala.
        const float In=DuelSmooth(Age/.5f);
        FVector2D Pos=FMath::Lerp(C.From,C.Pos,In)+FVector2D(0,-150*FMath::Sin(PI*In));
        float Scale=FMath::Lerp(.45f,1.f,In)*(1.f+.12f*FMath::Max(0.f,1.f-FMath::Abs(Age-.5f)/.12f)),Alpha=A*FMath::Min(1.f,Age/.12f);
        const bool Cut=C.State==2;const float Gone=Cut?DuelSmooth(Since/.6f):0.f; // anulada: se apaga y se encoge un poco en su sitio
        Scale*=(1.f-.06f*Gone)*Size;const bool bCovered=Cover>0;
        const bool Option=DuelPicking()&&Duel.ChoiceOptions.Contains(C.Serial),Over=Option&&DuelPickAt(AimMouse)==C.Serial;
        if(Over||bFocus)Scale*=1.07f;
        const float Angle=FMath::DegreesToRadians((!bName?0.f:C.Serial%2?2.2f:-1.6f)+(1-In)*(C.From.X<1920?-28.f:28.f));
        const FSlateRenderTransform Turn{TQuat2<float>(Angle)};const FVector2D S=FVector2D(DuelCardW,DuelCardH)*Scale;
        auto Box=[&](int32 Layer,FVector2D Grow,const FSlateBrush* B,FLinearColor Tint)
        {FSlateDrawElement::MakeBox(E,Layer,G.ToPaintGeometry(S+Grow*2,FSlateLayoutTransform(Pos-S*.5f-Grow),Turn,FVector2f(.5f,.5f)),B,ESlateDrawEffect::None,Tint);};
        const FLinearColor Edge=Over?Hex(TEXT("FF4A38")):C.State==0?Hex(TEXT("E8B84A")):C.State==1?Hex(TEXT("4FB8C9")):FMath::Lerp(Hex(TEXT("D8402A")),Hex(TEXT("6B645C")),Gone);
        // Pendiente late en dorado; al funcionar destella en turquesa.
        const float Halo=Over?.24f:C.State==0?.10f+.05f*FMath::Sin(float(AnimationTime)*4.f):C.State==1?.26f*FMath::Max(0.f,1.f-Since/.9f):0.f;
        Box(L,FVector2D(26,30)*Size,&CardFrameBrush,FLinearColor(0,0,0,.22f*Alpha));
        if(Halo>0)for(int32 K=4;K>=1;--K)Box(L,FVector2D(K*13.f,K*13.f)*Size,&CardFrameBrush,FLinearColor(Edge.R,Edge.G,Edge.B,Halo*Alpha));
        Box(L,FVector2D(8,8)*FMath::Max(.6f,Size),&CardFrameBrush,FLinearColor(Edge.R,Edge.G,Edge.B,(C.State==1?.75f:1.f)*Alpha));
        const TArray<FSlateBrush>& Faces=Cut&&HandDimBrushes.IsValidIndex(Type)&&HandDimBrushes[Type].GetResourceObject()?HandDimBrushes:HandBrushes;
        Box(L+1,FVector2D::ZeroVector,&Faces[Type],FLinearColor(1,1,1,Alpha));
        if(Cut)Box(L+1,FVector2D::ZeroVector,&CutVeilBrush,Hex(TEXT("B8B2AA"),.24f*Gone*Alpha));
        if(In<.95f)return;
        // Quién la jugó, sobre la parte que siempre queda a la vista, y qué fue de ella.
        const float LabelX=Pos.X-Cover,Tick=C.State==1?46.f:0.f;
        if(bName)
        {
            const FString Name=C.Actor==LocalPlayer?FString(TEXT("Tú")):Who(C.Actor);const FSlateFontInfo NF=Barlow(38,700);const FVector2D NS=Measure(Name,NF);
            const float LW=NS.X+Tick+40,NX=LabelX-LW*.5f+20;
            const FBox2D Label(FVector2D(LabelX-LW*.5f,Pos.Y+S.Y*.5f-NS.Y-4),FVector2D(LabelX+LW*.5f,Pos.Y+S.Y*.5f+8));
            MomentBox(G,E,L+2,Label,C.State==1?ChipStopBrush:MomentPanelBrush,Alpha);
            TextAt(G,E,L+2,Name,NF,FVector2D(NX+Tick,Label.GetCenter().Y-NS.Y*.5f),Cut?Hex(TEXT("A89F96"),Alpha):Hex(TEXT("FFF4DE"),Alpha));
            if(C.State==1){const FVector2D M(NX+14,Label.GetCenter().Y);SignalLines(G,E,L+2,{M+FVector2D(-14,1),M+FVector2D(-4,12),M+FVector2D(16,-12)},Hex(TEXT("A6E4EE"),Alpha),6);}
        }
        if(Cut)
        {
            // La cruz marca el golpe y se va; queda el sello.
            const float Draw=FMath::Clamp(Since/.22f,0.f,1.f),Cross=Alpha*(1.f-.85f*FMath::Clamp((Since-.7f)/.5f,0.f,1.f));const FVector2D H=S*.36f;
            SignalLines(G,E,L+2,{Pos-H,Pos-H+H*2*Draw},Hex(TEXT("FF4A38"),Cross),13*FMath::Max(.6f,Size));
            SignalLines(G,E,L+2,{Pos+FVector2D(H.X,-H.Y),Pos+FVector2D(H.X-2*H.X*Draw,-H.Y+2*H.Y*Draw)},Hex(TEXT("FF4A38"),Cross),13*FMath::Max(.6f,Size));
            const FString Seal=TEXT("ANULADA");const FSlateFontInfo SF=SpacedBarlow(!bName?FMath::RoundToInt(40*Size):bCovered?24:32,700);const FVector2D SS=Measure(Seal,SF);const float SA=Alpha*Gone;
            const FVector2D SC(LabelX,bName?Pos.Y-S.Y*.5f+46:Pos.Y+S.Y*.5f-34*Size-8);MomentBox(G,E,L+2,FBox2D(SC-SS*.5f-FVector2D(16,8),SC+SS*.5f+FVector2D(16,8)),SealBrush,SA);
            TextAt(G,E,L+2,Seal,SF,SC-SS*.5f,Hex(TEXT("E4DCD2"),SA));
        }
    }
    // Placa junto a la figura, sobre el borde de la mesa: papel en el duelo, nombre, heridas, cartas y estados.
    void DrawDuelPlate(const FGeometry& G,FSlateWindowElementList& E,int32 L,int32 P,bool bDefender,float A) const
    {
        if(!Duel.Valid(P))return;A*=DuelSmooth(DuelIn[P]);
        TArray<FString> States;
        if(!Duel.Alive(P))States.Add(CastInfo(CastOf(P)).bFeminine?TEXT("Eliminada"):TEXT("Eliminado"));
        else {if(Duel.Shield[P])States.Add(TEXT("Escudo"));if(Duel.Poison[P])States.Add(TEXT("Veneno"));if(Duel.Frozen[P]>0)States.Add(TEXT("Congelación"));if(Duel.NoTarget[P])States.Add(TEXT("No target"));}
        const float X=1920+(bDefender?1:-1)*DuelFigureX,W=540,H=States.IsEmpty()?222:272,Y=1010;
        const FBox2D R(FVector2D(X-W*.5f,Y),FVector2D(X+W*.5f,Y+H));MomentBox(G,E,L,R,bDefender?PlateDefendBrush:PlateTargetBrush,A);
        const FString Role=bDefender?TEXT("SE DEFIENDE"):TEXT("ATACA");const FSlateFontInfo RF=SpacedBarlow(30,700);
        TextAt(G,E,L+1,Role,RF,FVector2D(X-Measure(Role,RF).X*.5f,Y+14),bDefender?Hex(TEXT("A6E4EE"),A):Hex(TEXT("FF8A70"),A));
        const FString Name=CastInfo(CastOf(P)).Name;const FSlateFontInfo NF=Pirata(70),MF=SpacedBarlow(34,700);
        const FVector2D NS=Measure(Name,NF);const float Me=P==LocalPlayer?Measure(TEXT("TÚ"),MF).X+20:0.f,NX=X-(NS.X+Me)*.5f;
        TextAt(G,E,L+1,Name,NF,FVector2D(NX,Y+48),Hex(TEXT("FFF4DE"),A));
        if(Me>0)TextAt(G,E,L+1,TEXT("TÚ"),MF,FVector2D(NX+NS.X+20,Y+70),Hex(TEXT("E8B84A"),A));
        const int32 Cards=Duel.Hands[P].Num();const FString Count=FString::Printf(TEXT("%d %s"),Cards,Cards==1?TEXT("carta"):TEXT("cartas"));
        const FSlateFontInfo CF=Barlow(40,600);const float WoundsW=4*44+3*14,CW=Measure(Count,CF).X,CX=X-(WoundsW+34+CW)*.5f;
        if(A>.6f)DrawWoundRow(G,E,L+1,FVector2D(CX,Y+150),Duel.Wounds[P],44.f,14.f);
        TextAt(G,E,L+1,Count,CF,FVector2D(CX+WoundsW+34,Y+146),Hex(TEXT("D9C3A0"),A));
        if(!States.IsEmpty()){const FString T=FString::Join(States,TEXT(" · "));const FSlateFontInfo SF=Barlow(36,600);TextAt(G,E,L+1,T,SF,FVector2D(X-Measure(T,SF).X*.5f,Y+212),Hex(TEXT("A6E4EE"),A));}
    }
    // Tipo de daño y qué lo detiene, bajo la bala, mientras te defiendes.
    void DrawDefenseChips(const FGeometry& G,FSlateWindowElementList& E,int32 L,float A) const
    {
        FString Damage,Stops;DefenseChips(Damage,Stops);const FSlateFontInfo F=SpacedBarlow(38,700);
        const FVector2D DS=Measure(Damage,F),SS=Measure(Stops,F);const float DW=DS.X+58,SW=SS.X+58,H=DS.Y+30,X=1920-(DW+24+SW)*.5f,Y=1262;
        MomentBox(G,E,L,FBox2D(FVector2D(X,Y),FVector2D(X+DW,Y+H)),ChipDamageBrush,A);TextAt(G,E,L+1,Damage,F,FVector2D(X+29,Y+15),Hex(TEXT("E8D6B8"),A));
        MomentBox(G,E,L,FBox2D(FVector2D(X+DW+24,Y),FVector2D(X+DW+24+SW,Y+H)),ChipStopBrush,A);TextAt(G,E,L+1,Stops,F,FVector2D(X+DW+24+29,Y+15),Hex(TEXT("A6E4EE"),A));
    }
