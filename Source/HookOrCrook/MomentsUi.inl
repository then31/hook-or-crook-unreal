    // Rediseño v1, etapa 5: momentos de cámara (ventana de defensa e impacto de @#$%!).
    // Solo presentación: lee el estado del duelo y llama a las mismas acciones de siempre.
    TArray<TStrongObjectPtr<UTexture2D>> MomentTextures;
    TArray<FSlateBrush> BulletFaceBrushes,HandDimBrushes,FigureBrushes,FigureGlowBrushes;
    FSlateBrush DefenseBgBrush,ImpactArtBrush;
    float DefenseAlpha=0,ImpactAlpha=0,ImpactAge=0;
    bool bImpactActive=false;
    struct FMomentSnap {int32 Wounds[6]={};bool Alive[6]={};bool Frozen[6]={};};
    FMomentSnap MomentSnapshot,ImpactBefore;
    void LoadMomentAssets()
    {
        auto Brush=[&](const FString& Path,FSlateBrush& Out)
        {
            UTexture2D* T=LoadObject<UTexture2D>(nullptr,*Path);
            if(T)MomentTextures.Emplace(T);
            Out=FSlateBrush();Out.SetResourceObject(T);Out.DrawAs=ESlateBrushDrawType::Image;
            if(T)Out.ImageSize=FVector2D(T->GetSizeX(),T->GetSizeY());
        };
        const FString M=TEXT("/Game/HookOrCrook/Textures/Redesign/Moments/");
        BulletFaceBrushes.SetNum(10);HandDimBrushes.SetNum(17);FigureBrushes.SetNum(5);FigureGlowBrushes.SetNum(5);
        for(int32 I=0;I<10;++I)Brush(M+FString::Printf(TEXT("T_BulletFace_%02d.T_BulletFace_%02d"),I,I),BulletFaceBrushes[I]);
        for(int32 I=0;I<17;++I)Brush(FString::Printf(TEXT("/Game/HookOrCrook/Textures/Redesign/Hand/T_Hand_%02d_Dim.T_Hand_%02d_Dim"),I,I),HandDimBrushes[I]);
        for(int32 C=0;C<5;++C)
        {
            const FString Key=CastInfo(C).Key;
            Brush(FString::Printf(TEXT("/Game/HookOrCrook/Textures/Redesign/Rivals/T_Rival_%s.T_Rival_%s"),*Key,*Key),FigureBrushes[C]);
            Brush(M+FString::Printf(TEXT("T_FigureGlow_%s.T_FigureGlow_%s"),*Key,*Key),FigureGlowBrushes[C]);
        }
        Brush(M+TEXT("T_Defense_Bg.T_Defense_Bg"),DefenseBgBrush);
        Brush(M+TEXT("T_Impact_Art.T_Impact_Art"),ImpactArtBrush);
    }

    // --- Estado ---
    bool DefenseMomentWanted() const
    {
        return bDuel&&MenuScreen==0&&Duel.Phase==EHookDuelPhase::Defense&&Duel.Target==LocalPlayer&&IsLocalDecision()
            &&!TableAiming()&&!HandChoosing()&&!HasActionChoice()&&InspectSlot==INDEX_NONE&&Controller.IsValid()&&!Controller->IsBulletRevealing()&&!RevealHolding();
    }
    bool DefenseMomentShown() const {return DefenseAlpha>.5f&&DefenseMomentWanted();}
    bool ImpactShown() const {return bImpactActive&&ImpactAlpha>.5f;}
    // Mientras se lee el impacto, ni los bots ni el avance asistido pasan el resultado.
    bool ImpactHolding() const {return bImpactActive&&ImpactAge<3.2f;}
    // SyncDuel la llama cuando el motor retira @#$%! (la foto es del cuadro anterior a la explosión).
    void ArmImpact(){bImpactActive=true;ImpactAge=0;ImpactBefore=MomentSnapshot;}
    void TickMoments(float Delta)
    {
        TickReveal(Delta);
        const float Step=Delta/.3f;
        DefenseAlpha=FMath::Clamp(DefenseAlpha+(DefenseMomentWanted()?Step:-Step),0.f,1.f);
        // El impacto dura mientras se muestra el resultado de la explosión (o 4 s si terminó la partida).
        if(bImpactActive&&(!bDuel||MenuScreen!=0||!(Duel.Phase==EHookDuelPhase::Result||Duel.Phase==EHookDuelPhase::Finished)))bImpactActive=false;
        if(bImpactActive){ImpactAge+=Delta;if(Duel.Phase==EHookDuelPhase::Finished&&ImpactAge>4.f)bImpactActive=false;}
        ImpactAlpha=FMath::Clamp(ImpactAlpha+(bImpactActive?Step:-Step),0.f,1.f);
        // Foto del cuadro anterior a la explosión: heridas, vivos y congelados.
        if(!bImpactActive&&bDuel)for(int32 P=0;P<6;++P){MomentSnapshot.Wounds[P]=Duel.Wounds[P];MomentSnapshot.Alive[P]=Duel.Alive(P);MomentSnapshot.Frozen[P]=Duel.Frozen[P]>0;}
    }

    // --- Ventana de defensa: geometría ---
    FBox2D MomentCardRect(int32 I,int32 N,int32 Id) const
    {
        const float W=336,H=475,Step=N>1?FMath::Min(372.f,1660.f/(N-1)):0.f;
        const float X=1920.f-W*.5f+(I-(N-1)*.5f)*Step;
        float Y=CardPlayable(Id)?1680.f:1800.f;if(Id==Hovered||Id==State.SelectedCard)Y-=40.f;
        return FBox2D(FVector2D(X,Y),FVector2D(X+W,Y+H));
    }
    int32 MomentCardAt(FVector2D P) const
    {
        const int32 N=State.Hand.Num();
        for(int32 I=N-1;I>=0;--I)if(MomentCardRect(I,N,State.Hand[I]).IsInside(P))return State.Hand[I];
        return INDEX_NONE;
    }
    static FBox2D MomentPanelRect(){return FBox2D(FVector2D(2952,1580),FVector2D(3744,2070));}
    static FBox2D MomentMainRect(){return FBox2D(FVector2D(2990,1790),FVector2D(3706,1910));}
    static FBox2D MomentTakeRect(){return FBox2D(FVector2D(2990,1934),FVector2D(3706,2034));}
    bool MomentHasSelection() const {return State.Hand.Contains(State.SelectedCard);}
    bool MomentClickable(FVector2D P) const
    {return MomentCardAt(P)!=INDEX_NONE||MomentMainRect().IsInside(P)||(MomentHasSelection()&&MomentTakeRect().IsInside(P));}
    void DefenseMomentClick(FVector2D P,const FKey& Button)
    {
        if(Button==EKeys::RightMouseButton){State.Cancel();return;}
        if(Button!=EKeys::LeftMouseButton)return;
        const bool Selected=MomentHasSelection();
        if(Selected&&MomentMainRect().IsInside(P)){if(CardPlayable(State.SelectedCard))PlaySelected();return;}
        if((Selected?MomentTakeRect():MomentMainRect()).IsInside(P)){State.Cancel();DuelPrimary();return;}
        if(Busy())return;
        const int32 Id=MomentCardAt(P);
        if(Id!=INDEX_NONE){if(Id==State.SelectedCard)State.Cancel();else State.SelectCard(Id);}
        else if(!MomentPanelRect().IsInside(P))State.Cancel();
    }
    void ImpactClick(FVector2D P,const FKey& Button)
    {if(Button==EKeys::LeftMouseButton&&IsLocalDecision()&&Duel.Phase!=EHookDuelPhase::Finished&&OverPrimary(P))DuelPrimary();}

    // --- Textos de la defensa ---
    bool DefensePendingDamage() const
    {
        if(Duel.bPrevented)return false;
        if(Duel.NormalDamage())return !Duel.bBlocked&&!Duel.Shield[LocalPlayer];
        return Duel.bSecondary||Duel.bSnakeDamage||Duel.BulletType==1;
    }
    void DefenseChips(FString& Damage,FString& Stops) const
    {
        if(Duel.bSecondary){Damage=TEXT("DAÑO DIRIGIDO");Stops=TEXT("SE EVITA: REDIRIGIR");return;}
        if(Duel.bSnakeDamage){Damage=TEXT("DAÑO DE VENENO");Stops=TEXT("SE EVITA: ESQUIVAR");return;}
        switch(Duel.BulletType)
        {
        case 0:case 3:case 4:Damage=TEXT("DAÑO NORMAL");Stops=TEXT("SE EVITA: BLOQUEAR · ESQUIVAR · REDIRIGIR");return;
        case 1:Damage=TEXT("DAÑO PERFORANTE");Stops=TEXT("SE EVITA: ESQUIVAR · REDIRIGIR");return;
        case 5:Damage=TEXT("ESTADO");break;
        case 6:Damage=TEXT("CURACIÓN");break;
        case 8:Damage=TEXT("ROBAR CARTA");break;
        case 9:Damage=TEXT("DESCARTAR CARTA");break;
        default:Damage=TEXT("SIN EFECTO");break;
        }
        Stops=TEXT("SE PUEDE REDIRIGIR");
    }

    // --- Dibujo común ---
    void DrawFigure(const FGeometry& G,FSlateWindowElementList& E,int32 L,int32 Cast,float Left,float Top,float FigureH,bool bMirror,FLinearColor Glow,float Alpha,float Bright=.95f) const
    {
        if(!FigureBrushes.IsValidIndex(Cast)||!FigureBrushes[Cast].GetResourceObject())return;
        const FHocCast& C=CastInfo(Cast);
        const float CanvasH=FigureH/C.FigureFraction,CanvasW=CanvasH*C.CanvasAspect,Pad=CanvasH*(1-C.FigureFraction)*.5f;
        const FVector2D Size(CanvasW,CanvasH),Pos(Left-Pad,Top-Pad);
        const FSlateRenderTransform Flip(TScale2<float>(bMirror?-1.f:1.f,1.f));
        if(Glow.A>0&&FigureGlowBrushes.IsValidIndex(Cast)&&FigureGlowBrushes[Cast].GetResourceObject())
            for(int32 K=0;K<2;++K)
            {
                const FVector2D Grow=Size*(.012f+K*.018f);FLinearColor T=Glow;T.A*=Alpha*(K?.55f:.8f);
                FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(Size+Grow*2,FSlateLayoutTransform(Pos-Grow),Flip,FVector2f(.5f,.5f)),&FigureGlowBrushes[Cast],ESlateDrawEffect::None,T);
            }
        FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(Size,FSlateLayoutTransform(Pos),Flip,FVector2f(.5f,.5f)),&FigureBrushes[Cast],ESlateDrawEffect::None,FLinearColor(Bright,Bright,Bright,Alpha));
    }
    // Texto centrado con sombra dura y halo de color (copias desplazadas con poca opacidad).
    void GlowText(const FGeometry& G,FSlateWindowElementList& E,int32 L,const FString& T,const FSlateFontInfo& F,float CenterX,float Top,FLinearColor Color,FLinearColor Shadow,float ShadowY,FLinearColor Halo,float HaloR,float Alpha) const
    {
        const FVector2D S=Measure(T,F);const FVector2D P(CenterX-S.X*.5f,Top);
        for(int32 K=0;K<12;++K)
        {
            const float A=K*2*PI/12;FLinearColor H=Halo;H.A*=Alpha*.16f;
            TextAt(G,E,L,T,F,P+FVector2D(FMath::Cos(A),FMath::Sin(A))*HaloR,H);
        }
        Shadow.A*=Alpha;TextAt(G,E,L+1,T,F,P+FVector2D(0,ShadowY),Shadow);
        Color.A*=Alpha;TextAt(G,E,L+2,T,F,P,Color);
    }
    void MomentBox(const FGeometry& G,FSlateWindowElementList& E,int32 L,const FBox2D& R,const FSlateBrush& B,float Alpha) const
    {FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&B,ESlateDrawEffect::None,Fill(B,Alpha));}

    FSlateRoundedBoxBrush ChipDamageBrush{Hex(TEXT("1B0D09")),10.f,Hex(TEXT("8A6A3E")),2.5f};
    FSlateRoundedBoxBrush ChipStopBrush{Hex(TEXT("0F262A")),10.f,Hex(TEXT("4FB8C9")),2.5f};
    FSlateRoundedBoxBrush MomentPanelBrush{Hex(TEXT("1B0D09"),.93f),19.f,Hex(TEXT("7A5A2E")),2.5f};
    FSlateRoundedBoxBrush TakeBrush{Hex(TEXT("2A130C")),19.f,Hex(TEXT("C9973A")),2.5f};
    FSlateRoundedBoxBrush TakeHoverBrush{Hex(TEXT("3A1C10")),19.f,Hex(TEXT("FFCF6A")),3.5f};
    FSlateRoundedBoxBrush PlayTealBrush{Hex(TEXT("0F262A")),19.f,Hex(TEXT("4FB8C9")),3.5f};
    FSlateRoundedBoxBrush PlayTealHoverBrush{Hex(TEXT("163A40")),19.f,Hex(TEXT("A6E4EE")),4.f};
    FSlateRoundedBoxBrush PlayOffBrush{Hex(TEXT("1B1410")),19.f,Hex(TEXT("4A3A2A")),2.5f};
    FSlateRoundedBoxBrush CardFrameBrush{FLinearColor::White,24.f};
    FSlateRoundedBoxBrush NoteBrush{Hex(TEXT("0D0604"),.8f),14.f,Hex(TEXT("C9973A")),2.5f};
    FSlateRoundedBoxBrush TagBrush{FLinearColor::White,14.f};

    void DrawMoments(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(ImpactAlpha>0){DrawImpactMoment(G,E,L,ImpactAlpha);return;}
        // Etapa 7: el duelo como espectador va debajo; si la bala pasa a apuntarte, la ventana de defensa entra encima.
        if(SpectatorAlpha>0)DrawSpectatorMoment(G,E,L,SpectatorAlpha);
        if(DefenseAlpha>0)DrawDefenseMoment(G,E,L+(SpectatorAlpha>0?9:0),DefenseAlpha);
        if(RevealAlpha>0)DrawRevealMoment(G,E,L+1,RevealAlpha);
    }

    // --- Ventana de defensa ---
    void DrawDefenseMoment(const FGeometry& G,FSlateWindowElementList& E,int32 L,float Alpha) const
    {
        const auto White=FCoreStyle::Get().GetBrush("WhiteBrush");
        // Entra con un leve acercamiento (0,3 s); el fondo cubre la mesa.
        if(DefenseBgBrush.GetResourceObject())FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(3840,2160),FSlateLayoutTransform(FVector2D::ZeroVector)),&DefenseBgBrush,ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
        else FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(),White,ESlateDrawEffect::None,Hex(TEXT("1F0907"),Alpha));
        const float Ease=1-FMath::Pow(1-Alpha,3.f),Slide=(1-Ease)*120.f;
        const int32 Attacker=Duel.bSnakeDamage?INDEX_NONE:Duel.EffectSender();
        DrawFigure(G,E,L+1,FMath::Clamp(LocalCast,0,4),144-Slide,264,2064,false,FLinearColor::Transparent,Alpha);
        if(Duel.Valid(Attacker)&&Attacker!=LocalPlayer)DrawFigure(G,E,L+1,CastOf(Attacker),2592+Slide,144,2160,true,Hex(TEXT("FF3B2E"),.6f),Alpha);
        // Título.
        const FString Kicker=FString::Printf(TEXT("TURNO %d · VENTANA DE DEFENSA"),FMath::Max(1,Duel.Turn));
        const FSlateFontInfo KF=SpacedBarlow(43,700);const FVector2D KS=Measure(Kicker,KF);
        TextAt(G,E,L+3,Kicker,KF,FVector2D(1920-KS.X*.5f,82),Hex(TEXT("FF8A70"),Alpha));
        // Un disparo desviado (Switcheroo, Return to Sender…) lo envía otro: el título nombra a quien lo desvió.
        const FString Title=Duel.bSnakeDamage?FString(TEXT("¡Te muerde la serpiente!")):!Duel.bSecondary&&Duel.Sender!=INDEX_NONE&&Duel.Valid(Duel.Sender)&&Duel.Sender!=LocalPlayer?FString::Printf(TEXT("¡%s te desvía el disparo!"),CastInfo(CastOf(Duel.Sender)).Name):Duel.Valid(Attacker)&&Attacker!=LocalPlayer?FString::Printf(TEXT("¡%s te dispara!"),CastInfo(CastOf(Attacker)).Name):FString(TEXT("¡Te alcanza el disparo!"));
        float TPx=173;FSlateFontInfo TF=Pirata(TPx);while(TPx>96&&Measure(Title,TF).X>2600){TPx-=5;TF=Pirata(TPx);}
        GlowText(G,E,L+3,Title,TF,1920,82+KS.Y+4,Hex(TEXT("FFF4DE")),Hex(TEXT("4A0D08")),10,Hex(TEXT("D8402A")),18,Alpha);
        // Bala revelada (768 x 1056, girada −3°; la textura lleva 80 de margen para el brillo).
        const int32 Type=FMath::Clamp(Duel.BulletType,0,9);
        if(BulletFaceBrushes[Type].GetResourceObject())
        {
            const float Scale=.92f+.08f*Ease;const FVector2D Size=FVector2D(928,1216)*Scale,Center(1920,456+528);
            FSlateDrawElement::MakeBox(E,L+4,G.ToPaintGeometry(Size,FSlateLayoutTransform(Center-Size*.5f),FSlateRenderTransform(TQuat2<float>(FMath::DegreesToRadians(-3.f))),FVector2f(.5f,.5f)),&BulletFaceBrushes[Type],ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
        }
        // Chips: tipo de daño y qué la detiene.
        FString Damage,Stops;DefenseChips(Damage,Stops);
        const FSlateFontInfo CF=SpacedBarlow(38,700);
        const FVector2D DS=Measure(Damage,CF),SS=Measure(Stops,CF);
        const float DW=DS.X+58,SW=SS.X+58,ChipH=DS.Y+30,X0=1920-(DW+24+SW)*.5f,ChipY=1550;
        MomentBox(G,E,L+5,FBox2D(FVector2D(X0,ChipY),FVector2D(X0+DW,ChipY+ChipH)),ChipDamageBrush,Alpha);
        TextAt(G,E,L+6,Damage,CF,FVector2D(X0+29,ChipY+15),Hex(TEXT("E8D6B8"),Alpha));
        MomentBox(G,E,L+5,FBox2D(FVector2D(X0+DW+24,ChipY),FVector2D(X0+DW+24+SW,ChipY+ChipH)),ChipStopBrush,Alpha);
        TextAt(G,E,L+6,Stops,CF,FVector2D(X0+DW+24+29,ChipY+15),Hex(TEXT("A6E4EE"),Alpha));
        // La mano en fila: suben y brillan en turquesa solo las cartas que sirven ahora.
        const int32 N=State.Hand.Num();
        for(int32 I=0;I<N;++I)
        {
            const int32 Id=State.Hand[I],CardType=FMath::Clamp(Id/4,0,16);const bool Ok=CardPlayable(Id);
            const FBox2D R=MomentCardRect(I,N,Id);const bool Focus=Id==Hovered||Id==State.SelectedCard;
            const int32 CL=L+5+(Focus?2:0);
            if(Ok)
            {
                for(int32 K=4;K>=1;--K){const FVector2D Grow(K*10.f,K*10.f);FSlateDrawElement::MakeBox(E,CL,G.ToPaintGeometry(R.GetSize()+Grow*2,FSlateLayoutTransform(R.Min-Grow)),&CardFrameBrush,ESlateDrawEffect::None,Hex(TEXT("4FB8C9"),(Focus?.16f:.1f)*Alpha));}
                FSlateDrawElement::MakeBox(E,CL,G.ToPaintGeometry(R.GetSize()+FVector2D(20,20),FSlateLayoutTransform(R.Min-FVector2D(10,10))),&CardFrameBrush,ESlateDrawEffect::None,Hex(TEXT("4FB8C9"),Alpha));
            }
            else FSlateDrawElement::MakeBox(E,CL,G.ToPaintGeometry(R.GetSize()+FVector2D(0,28),FSlateLayoutTransform(R.Min+FVector2D(0,14))),&CardFrameBrush,ESlateDrawEffect::None,FLinearColor(0,0,0,.5f*Alpha));
            const TArray<FSlateBrush>& Faces=Ok?HandBrushes:HandDimBrushes;
            if(Faces.IsValidIndex(CardType)&&Faces[CardType].GetResourceObject())
                FSlateDrawElement::MakeBox(E,CL+1,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&Faces[CardType],ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
            if(Id==State.SelectedCard)SignalLines(G,E,CL+1,{R.Min+FVector2D(-10,-10),FVector2D(R.Max.X+10,R.Min.Y-10),FVector2D(R.Max.X+10,R.Max.Y),FVector2D(R.Min.X-10,R.Max.Y),R.Min+FVector2D(-10,-10)},Hex(TEXT("FFCF6A"),Alpha),6);
        }
        // Tu placa abajo a la izquierda: nombre y heridas.
        {
            const FBox2D P(FVector2D(96,1848),FVector2D(96+420,1848+168));
            MomentBox(G,E,L+5,P,MomentPanelBrush,Alpha);
            const FString Name=CastInfo(FMath::Clamp(LocalCast,0,4)).Name;const FSlateFontInfo NF=Pirata(67);const FVector2D NS=Measure(Name,NF);
            TextAt(G,E,L+6,Name,NF,P.Min+FVector2D(38,22),Hex(TEXT("F3E6CF"),Alpha));
            TextAt(G,E,L+6,TEXT("TÚ"),SpacedBarlow(36,700),P.Min+FVector2D(38+NS.X+24,22+NS.Y*.5f-22),Hex(TEXT("E8B84A"),Alpha));
            DrawWoundRow(G,E,L+6,P.Min+FVector2D(38,22+NS.Y+8),Duel.Wounds[LocalPlayer],43.f,14.f);
        }
        // Panel de la derecha: indicación, jugar la carta elegida o recibir el efecto.
        const FBox2D Panel=MomentPanelRect();MomentBox(G,E,L+5,Panel,MomentPanelBrush,Alpha);
        const FVector2D RingC=Panel.Min+FVector2D(38+67,38+67);
        FSlateDrawElement::MakeBox(E,L+6,G.ToPaintGeometry(FVector2D(134,134),FSlateLayoutTransform(RingC-FVector2D(67,67))),&CircleBrush,ESlateDrawEffect::None,Hex(TEXT("3A2410"),Alpha));
        FSlateDrawElement::MakeBox(E,L+6,G.ToPaintGeometry(FVector2D(106,106),FSlateLayoutTransform(RingC-FVector2D(53,53))),&CircleBrush,ESlateDrawEffect::None,Hex(TEXT("1B0D09"),Alpha));
        SignalCircle(G,E,L+7,RingC,60,Hex(TEXT("E8B84A"),Alpha),8);
        SignalIcon(G,E,L+7,RingC+FVector2D(0,-4),2,Hex(TEXT("F3E6CF"),Alpha),26);
        const bool Selected=MomentHasSelection();const bool SelOk=Selected&&CardPlayable(State.SelectedCard);
        // Sin daño pendiente (Reload!, Shocker!… o el daño ya evitado) no se habla de "recibir el daño".
        FString Hint=DefensePendingDamage()?TEXT("Elige una defensa o recibe el daño"):TEXT("Puedes jugar una carta o dejar que la bala se resuelva");
        if(Selected&&!SelOk){const FString Reason=Duel.CardReason(LocalPlayer,State.SelectedCard);if(!Reason.IsEmpty())Hint=Reason;}
        else if(SelOk)Hint=FHookActionCardInfo::ForId(State.SelectedCard).Effect;
        // El texto entero tiene que caber entre el borde del panel y el botón: se reduce la letra antes que cortarlo
        // (Return to Sender quedaba en "En tu defensa," con el límite fijo de 3 líneas).
        const float HX=RingC.X+67+29,HW=Panel.Max.X-38-HX,HTop=Panel.Min.Y+18,HBottom=MomentMainRect().Min.Y-14;
        float HSize=41.f;FSlateFontInfo HF=Barlow(HSize,500);TArray<FString> Lines=WrapWords(Hint,HF,HW);
        while(HSize>26.f&&Lines.Num()*HSize*1.22f>HBottom-HTop){HSize-=1.f;HF=Barlow(HSize,500);Lines=WrapWords(Hint,HF,HW);}
        const float LineH=HSize*1.22f;const int32 MaxLines=FMath::Max(1,FMath::FloorToInt((HBottom-HTop)/LineH));
        if(Lines.Num()>MaxLines){Lines.SetNum(MaxLines);Lines.Last()+=TEXT("…");}
        float HY=FMath::Clamp(RingC.Y-Lines.Num()*LineH*.5f,HTop,HBottom-Lines.Num()*LineH);
        for(const FString& Line:Lines){TextAt(G,E,L+7,Line,HF,FVector2D(HX,HY),Hex(TEXT("F3E6CF"),Alpha));HY+=LineH;}
        const FString TakeLabel=DefensePendingDamage()?FString(TEXT("Recibir 1 herida")):PrimaryLabel();
        auto Button=[&](const FBox2D& R,const FString& Label,const FSlateBrush& Normal,const FSlateBrush& Hover,bool bEnabled,FLinearColor TextColor,bool bPirata)
        {
            const bool Over=bEnabled&&R.IsInside(AimMouse);
            MomentBox(G,E,L+6,R,Over?Hover:Normal,Alpha);
            float Px=bPirata?72.f:53.f;FSlateFontInfo F=bPirata?Pirata(Px):Barlow(Px,700);
            while(Px>34&&Measure(Label,F).X>R.GetSize().X-60){Px-=3;F=bPirata?Pirata(Px):Barlow(Px,700);}
            const FVector2D S=Measure(Label,F);TextColor.A*=Alpha;
            TextAt(G,E,L+7,Label,F,R.GetCenter()-S*.5f,TextColor);
        };
        if(Selected)
        {
            const FString Name=FHookActionCardInfo::ForId(State.SelectedCard).Name;
            Button(MomentMainRect(),FString::Printf(TEXT("Jugar %s"),*Name),SelOk?PlayTealBrush:PlayOffBrush,PlayTealHoverBrush,SelOk,SelOk?Hex(TEXT("E6FAFD")):Hex(TEXT("7A6A58")),true);
            Button(MomentTakeRect(),TakeLabel,TakeBrush,TakeHoverBrush,true,Hex(TEXT("F3E6CF")),false);
        }
        else Button(MomentMainRect(),TakeLabel,TakeBrush,TakeHoverBrush,true,Hex(TEXT("F3E6CF")),false);
        DrawTopButtons(G,E,L+7,false);
    }

    // --- Impacto de @#$%! ---
    void DrawImpactMoment(const FGeometry& G,FSlateWindowElementList& E,int32 L,float Alpha) const
    {
        const auto White=FCoreStyle::Get().GetBrush("WhiteBrush");
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(),White,ESlateDrawEffect::None,Hex(TEXT("1A0604"),Alpha));
        // El arte late un poco al entrar (escala 1,08 → 1).
        const float Age=FMath::Max(0.f,ImpactAge),Punch=1.f+.08f*FMath::Exp(-Age*3.f);
        if(ImpactArtBrush.GetResourceObject())
        {
            const FVector2D Size=FVector2D(3840,2160)*Punch;
            FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(Size,FSlateLayoutTransform(FVector2D(1920,1080)-Size*.5f)),&ImpactArtBrush,ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
        }
        // Destello inicial.
        const float Flash=FMath::Clamp(1.f-Age/.35f,0.f,1.f);
        if(Flash>0)FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(),White,ESlateDrawEffect::None,Hex(TEXT("FFD9A0"),.55f*Flash*Alpha));
        const FSlateFontInfo KF=SpacedBarlow(48,700);const FString Kicker=TEXT("BALA GLOBAL · SIN RESPUESTA POSIBLE");const FVector2D KS=Measure(Kicker,KF);
        TextAt(G,E,L+3,Kicker,KF,FVector2D(1920-KS.X*.5f,288),Hex(TEXT("FFD0A0"),Alpha));
        const FSlateFontInfo TF=Pirata(528);const float TitleTop=288+KS.Y-40;
        GlowText(G,E,L+3,TEXT("@#$%!"),TF,1920,TitleTop,Hex(TEXT("FFF1D6")),Hex(TEXT("6A1408")),19,Hex(TEXT("FF6A2A")),36,Alpha);
        const FString Body=TEXT("Todos los que no estén congelados reciben 1 daño inevitable");const FSlateFontInfo BF=Barlow(72,600);const FVector2D BS=Measure(Body,BF);
        const float BodyTop=TitleTop+Measure(TEXT("@#$%!"),TF).Y*.86f;
        TextAt(G,E,L+4,Body,BF,FVector2D(1920-BS.X*.5f,BodyTop+4),FLinearColor(0,0,0,.7f*Alpha));
        TextAt(G,E,L+5,Body,BF,FVector2D(1920-BS.X*.5f,BodyTop),Hex(TEXT("FFE6C8"),Alpha));
        // Fila de jugadores: −1 en rojo, 0 en hielo si estaba congelado, gris si queda eliminado.
        TArray<int32> Players;for(int32 P=0;P<Duel.PlayerCount;++P)if(ImpactBefore.Alive[P])Players.Add(P);
        const float ItemW=408,Gap=67,RowW=Players.Num()*ItemW+FMath::Max(0,Players.Num()-1)*Gap;
        for(int32 K=0;K<Players.Num();++K)
        {
            const int32 P=Players[K];const int32 Cast=CastOf(P);
            const int32 Delta=Duel.Wounds[P]-ImpactBefore.Wounds[P];const bool Out=!Duel.Alive(P),Frozen=Delta==0&&ImpactBefore.Frozen[P];
            const float Appear=FMath::Clamp((Age-.25f-K*.12f)/.3f,0.f,1.f);const float A=Alpha*Appear;
            const FVector2D C(1920-RowW*.5f+K*(ItemW+Gap)+ItemW*.5f,1344+180+(1-Appear)*40);
            const FLinearColor Ring=Frozen?Hex(TEXT("7FD3FF")):Out?Hex(TEXT("555555")):Hex(TEXT("E0563F"));
            if(PortraitBrushes.IsValidIndex(Cast)&&PortraitBrushes[Cast].GetResourceObject())
            {
                const FLinearColor Tint=Out?FLinearColor(.8f,.8f,.8f,A):Frozen?FLinearColor(.72f,.9f,1.f,A):FLinearColor(1,1,1,A);
                FSlateDrawElement::MakeBox(E,L+6,G.ToPaintGeometry(FVector2D(336,336),FSlateLayoutTransform(C-FVector2D(168,168))),&PortraitFor(Cast,Out),ESlateDrawEffect::None,Tint);
            }
            // Aro de 12 (línea): rojo si recibe daño, hielo si estaba congelado, gris si queda eliminado.
            SignalCircle(G,E,L+7,C,180,FLinearColor(0,0,0,.35f*A),6);
            SignalCircle(G,E,L+7,C,173,FLinearColor(Ring.R,Ring.G,Ring.B,A),12);
            const FString DeltaTag=Delta>0?FString::Printf(TEXT("−%d"),Delta):TEXT("0");const FSlateFontInfo GF=Pirata(72);const FVector2D GS=Measure(DeltaTag,GF);
            const FBox2D TagR(FVector2D(C.X+180+19-GS.X-58,C.Y-180-14),FVector2D(C.X+180+19,C.Y-180-14+GS.Y+10));
            FSlateDrawElement::MakeBox(E,L+8,G.ToPaintGeometry(TagR.GetSize(),FSlateLayoutTransform(TagR.Min)),&TagBrush,ESlateDrawEffect::None,Delta>0?Hex(TEXT("A8261A"),A):Hex(TEXT("1F5F7A"),A));
            TextAt(G,E,L+8,DeltaTag,GF,TagR.GetCenter()-GS*.5f,Hex(TEXT("FFF4DE"),A));
            const FString Name=CastInfo(Cast).Name;const FSlateFontInfo NF=Pirata(67);const FVector2D NS=Measure(Name,NF);
            TextAt(G,E,L+7,Name,NF,FVector2D(C.X-NS.X*.5f,C.Y+180+19),Hex(TEXT("FFF4DE"),A));
            const bool F=CastInfo(Cast).bFeminine;
            const FString Note=Out?FString::Printf(TEXT("%d DE 4 · %s"),FMath::Min(4,Duel.Wounds[P]),F?TEXT("ELIMINADA"):TEXT("ELIMINADO")):Frozen?FString::Printf(TEXT("%s · INMUNE"),F?TEXT("CONGELADA"):TEXT("CONGELADO")):FString::Printf(TEXT("%d DE 4 HERIDAS"),Duel.Wounds[P]);
            const FSlateFontInfo OF=SpacedBarlow(38,700);const FVector2D OS=Measure(Note,OF);
            TextAt(G,E,L+7,Note,OF,FVector2D(C.X-OS.X*.5f,C.Y+180+19+NS.Y+10),Out?Hex(TEXT("FF9A8A"),A):Frozen?Hex(TEXT("A6E4FF"),A):Hex(TEXT("FFD0A0"),A));
        }
        // Pie: la cadena termina.
        const FString Foot=TEXT("La cadena termina y esta bala sale del juego");const FSlateFontInfo FF=Barlow(48,600);const FVector2D FS=Measure(Foot,FF);
        const FBox2D FootR(FVector2D(1920-FS.X*.5f-53,1968),FVector2D(1920+FS.X*.5f+53,1968+FS.Y+48));
        MomentBox(G,E,L+5,FootR,NoteBrush,Alpha);
        TextAt(G,E,L+6,Foot,FF,FootR.GetCenter()-FS*.5f,Hex(TEXT("F3E6CF"),Alpha));
        // Si te toca cerrar el turno, el botón principal queda encima.
        if(IsLocalDecision()&&Duel.Phase!=EHookDuelPhase::Finished)
        {
            const FBox2D P=PrimaryRect();const FSlateBrush& B=OverPrimary(AimMouse)?PrimaryHoverBrush:PrimaryBrush;
            if(B.GetResourceObject())FSlateDrawElement::MakeBox(E,L+8,G.ToPaintGeometry(FVector2D(768,187),FSlateLayoutTransform(P.Min)),&B,ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
            const FString Label=PrimaryLabel();float Px=91;FSlateFontInfo PF=Pirata(Px);while(Px>50&&Measure(Label,PF).X>700){Px-=3;PF=Pirata(Px);}
            const FVector2D PS=Measure(Label,PF);TextAt(G,E,L+9,Label,PF,P.GetCenter()-PS*.5f+FVector2D(0,-4),Hex(TEXT("FFF4DE"),Alpha));
        }
        DrawTopButtons(G,E,L+8,false);
    }
