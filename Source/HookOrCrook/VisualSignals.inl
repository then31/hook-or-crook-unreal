    // FString::ToUpper solo cambia ASCII: "Daño" salía "DAñO". Esta versión pasa también las letras del español.
    static FString UpperEs(const FString& In)
    {
        FString S=In.ToUpper();
        static const TCHAR* Pairs[][2]={{TEXT("á"),TEXT("Á")},{TEXT("é"),TEXT("É")},{TEXT("í"),TEXT("Í")},{TEXT("ó"),TEXT("Ó")},{TEXT("ú"),TEXT("Ú")},{TEXT("ü"),TEXT("Ü")},{TEXT("ñ"),TEXT("Ñ")}};
        for(const auto& P:Pairs)S.ReplaceInline(P[0],P[1],ESearchCase::CaseSensitive);
        return S;
    }
    FLinearColor SignalGold() const {return FLinearColor(1,.68f,.16f,1);}
    void SignalText(const FGeometry& G,FSlateWindowElementList& E,int32 L,const FString& T,FVector2D P,int32 Size,FLinearColor Color) const
    {auto Font=FCoreStyle::GetDefaultFontStyle("Regular",Size);const FVector2D S=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T,Font);FSlateDrawElement::MakeText(E,L,G.ToPaintGeometry(S,FSlateLayoutTransform(P-S*.5f)),T,Font,ESlateDrawEffect::None,Color);}
    void SignalLines(const FGeometry& G,FSlateWindowElementList& E,int32 L,TArray<FVector2D> Points,FLinearColor Color,float Width=5) const
    {FSlateDrawElement::MakeLines(E,L,G.ToPaintGeometry(),Points,ESlateDrawEffect::None,Color,true,Width);}
    void SignalCircle(const FGeometry& G,FSlateWindowElementList& E,int32 L,FVector2D C,float Radius,FLinearColor Color,float Width=5) const
    {TArray<FVector2D> P;for(int32 I=0;I<=48;++I){float A=I*2*PI/48;P.Add(C+FVector2D(FMath::Cos(A),FMath::Sin(A))*Radius);}SignalLines(G,E,L,P,Color,Width);}
    // Geometric symbols remain readable without a symbol font or color alone.
    void SignalIcon(const FGeometry& G,FSlateWindowElementList& E,int32 L,FVector2D C,int32 Kind,FLinearColor Color,float R=24) const
    {
        // Icono dibujado (SourceArt/Redesign/Icons) teñido del color pedido; el contenido ocupa ~85 % del lienzo.
        if(IconBrushes.IsValidIndex(Kind)&&IconBrushes[Kind].GetResourceObject())
        {const float S=R*2.5f;FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(S,S),FSlateLayoutTransform(C-FVector2D(S,S)*.5f)),&IconBrushes[Kind],ESlateDrawEffect::None,Color);return;}
        if(Kind==0){SignalCircle(G,E,L,C,R*.65f,Color);for(int32 I=0;I<4;++I){FVector2D V(FMath::Cos(I*PI/2),FMath::Sin(I*PI/2));SignalLines(G,E,L,{C+V*R*.8f,C+V*R*1.3f},Color);}}
        if(Kind==1){for(int32 I=0;I<3;++I){FVector2D V(FMath::Cos(I*PI/3),FMath::Sin(I*PI/3));SignalLines(G,E,L,{C-V*R,C+V*R},Color);}SignalCircle(G,E,L,C,R*.45f,Color,3);}
        if(Kind==2){SignalLines(G,E,L,{C+FVector2D(-R,-R),C+FVector2D(R,-R),C+FVector2D(R,0),C+FVector2D(0,R),C+FVector2D(-R,0),C+FVector2D(-R,-R)},Color);}
        if(Kind==3){SignalLines(G,E,L,{C+FVector2D(-R,R),C+FVector2D(R,-R)},Color,7);SignalCircle(G,E,L,C,R,Color);}
        if(Kind==4){SignalLines(G,E,L,{C+FVector2D(-R,R*.8f),C+FVector2D(R*.6f,R*.3f),C+FVector2D(-R*.6f,-R*.3f),C+FVector2D(R,-R)},Color,7);SignalCircle(G,E,L,C+FVector2D(R,-R),6,Color);}
        if(Kind==5){SignalLines(G,E,L,{C+FVector2D(-R*.65f,-R),C+FVector2D(R,-R),C+FVector2D(R,-R*.3f),C+FVector2D(0,-R*.3f),C+FVector2D(-R*.25f,R),C+FVector2D(-R*.9f,R),C+FVector2D(-R*.65f,-R)},Color);}
    }
    void DrawWounds(const FGeometry& G,FSlateWindowElementList& E,int32 L,FVector2D C,int32 P) const
    {
        for(int32 I=0;I<4;++I){FVector2D Q=C+FVector2D((I-1.5f)*59,0);auto Color=I<Duel.Wounds[P]?FLinearColor(1,.30f,.23f,1):FLinearColor(.22f,.24f,.29f,1);SignalCircle(G,E,L,Q,18,Color,1.5f);if(I<Duel.Wounds[P]){SignalLines(G,E,L,{Q-FVector2D(9,9),Q+FVector2D(9,9)},Color);SignalLines(G,E,L,{Q+FVector2D(-9,9),Q+FVector2D(9,-9)},Color);}}
    }
    void DrawSeatSignals(const FGeometry& G,FSlateWindowElementList& E,int32 L,FVector2D C,int32 P) const
    {
        if(!bDuel)return;

        if(Duel.DecisionPlayer()==P&&Duel.Phase!=EHookDuelPhase::Revealing){SignalCircle(G,E,L,C,185,FLinearColor(.38f,.87f,1,.7f),2);}
        if(Duel.bBlocked&&Duel.Target==P)SignalIcon(G,E,L,C+FVector2D(210,30),2,FLinearColor(.5f,.9f,1,1),30);
        if(Duel.Target==P)SignalIcon(G,E,L,C+FVector2D(0,20),0,FLinearColor(1,.36f,.22f,1),48);
        DrawWounds(G,E,L,C+FVector2D(0,223),P);
        if(!Duel.Alive(P)){SignalLines(G,E,L,{C-FVector2D(100,100),C+FVector2D(100,100)},FLinearColor(.65f,.65f,.65f,1),12);SignalText(G,E,L,TEXT("FUERA"),C+FVector2D(0,280),27,FLinearColor::White);return;}
        int32 N=0;auto DrawStateBadge=[&](int32 Kind,const TCHAR* Label,FLinearColor Color){FVector2D Q=C+FVector2D(-90+N*175,292);SignalIcon(G,E,L,Q,Kind,Color,20);SignalText(G,E,L,Label,Q+FVector2D(0,46),22,Color);++N;};
        if(Duel.Frozen[P]>0)DrawStateBadge(1,TEXT("HIELO"),FLinearColor(.4f,.85f,1,1));
        if(Duel.Poison[P])DrawStateBadge(4,TEXT("VENENO"),FLinearColor(.6f,1,.3f,1));
        if(Duel.NoTarget[P])DrawStateBadge(3,TEXT("NO TARGET"),FLinearColor(.75f,.68f,1,1));
    }
    int32 VisualPhase() const
    {switch(HasActionChoice()?Duel.ChoiceReturn:Duel.ActionWindow()){case EHookDuelPhase::AwaitTurn:case EHookDuelPhase::StartStates:return 0;case EHookDuelPhase::ChooseTarget:return 1;case EHookDuelPhase::Attack:return 2;case EHookDuelPhase::Revealing:return 3;case EHookDuelPhase::AwaitDefense:case EHookDuelPhase::Defense:case EHookDuelPhase::BiteTarget:case EHookDuelPhase::DiscardChoice:return 4;default:return 5;}}
    int32 PreviousWounds[6]={},WoundDelta[6]={};
    bool PreviousNoTarget[6]={};double NoTargetLost[6]={-100,-100,-100,-100,-100,-100};
    double WoundChanged[6]={},AimChanged=-100;
    int32 PreviousTarget=INDEX_NONE,PreviousAttacker=INDEX_NONE;
    FVector2D SeatCenter(int32 P) const {return P==0?LocalAnchor():RivalCenter(P);}
    void ObserveVisualChanges()
    {
        for(int32 P=0;P<Duel.PlayerCount;++P)if(PreviousWounds[P]!=Duel.Wounds[P]){WoundDelta[P]=Duel.Wounds[P]-PreviousWounds[P];PreviousWounds[P]=Duel.Wounds[P];WoundChanged[P]=AnimationTime;}
        const int32 Attacker=Duel.bSecondary?Duel.BiteChooser:Duel.Active;
        if(PreviousTarget!=Duel.Target||PreviousAttacker!=Attacker){PreviousTarget=Duel.Target;PreviousAttacker=Attacker;AimChanged=AnimationTime;}
        ObserveNoTarget();
    }
    // La ficha de No Target desaparece de la placa sin aviso y parecía un fallo: se anota en el historial con el
    // motivo y se muestra un aviso breve sobre el jugador. Solo presentación; la regla está en LocalDuelState.h.
    void ObserveNoTarget()
    {
        int32 NewHolder=INDEX_NONE;
        for(int32 P=0;P<Duel.PlayerCount;++P)if(Duel.NoTarget[P]&&!PreviousNoTarget[P])NewHolder=P;
        for(int32 P=0;P<Duel.PlayerCount;++P)
        {
            if(!PreviousNoTarget[P]||Duel.NoTarget[P])continue;
            if(!Duel.Alive(P))continue; // La eliminación ya se anota.
            FString Why;
            if(Duel.Valid(NewHolder)&&NewHolder!=P)Why=FString::Printf(TEXT("%s se lleva la ficha"),*Duel.Name(NewHolder));
            else if(Duel.Frozen[P]>0)Why=TEXT("por la congelación");
            else if(Duel.LivingCount()<3)Why=TEXT("solo quedan dos jugadores");
            else if(Duel.Active==P)Why=TEXT("empieza su turno");
            else if(Duel.Valid(Duel.Target)&&Duel.Target!=P)Why=FString::Printf(TEXT("%s apunta a %s"),*Duel.Name(Duel.Active),*Duel.Name(Duel.Target));
            Duel.Log(TEXT("ESTADO"),Duel.Subject(P)+TEXT(" pierde No Target")+(Why.IsEmpty()?FString(TEXT(".")):FString::Printf(TEXT(" (%s)."),*Why)));
            NoTargetLost[P]=AnimationTime;
        }
        for(int32 P=0;P<6;++P)PreviousNoTarget[P]=Duel.NoTarget[P];
    }
    void DrawTableMotion(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(!bDuel)return;
        for(int32 P=0;P<Duel.PlayerCount;++P)
        {
            const double T=AnimationTime-NoTargetLost[P];if(T<0||T>=2.6)continue;
            const float A=float(FMath::Clamp(FMath::Min(T/.2,(2.6-T)/.5),0.0,1.0));
            FVector2D C=P==0?LocalAnchor()+FVector2D(0,-PortraitRadius-100):SeatCenter(P)+FVector2D(0,-60);C.Y-=float(T)*30;
            SignalText(G,E,L+1,TEXT("Pierde NO TARGET"),C,44,FLinearColor(.93f,.78f,.45f,A));
        }
        for(int32 P=0;P<Duel.PlayerCount;++P){double T=AnimationTime-WoundChanged[P];if(WoundDelta[P]&&T>=0&&T<2){auto C=P==0?LocalAnchor()+FVector2D(0,-PortraitRadius-40):SeatCenter(P);C.Y-=float(T)*65;SignalText(G,E,L,FString::Printf(TEXT("%s%d"),WoundDelta[P]>0?TEXT("−"):TEXT("+"),FMath::Abs(WoundDelta[P])),C,BlastAge()<2.1f&&WoundDelta[P]>0?150:62,WoundDelta[P]>0?FLinearColor(1,.3f,.2f,1):FLinearColor(.4f,1,.65f,1));}}
    }
    void Update3DSignals(const FGeometry& G)
    {
        if(!bDuel||Duel.Phase==EHookDuelPhase::Finished||InspectSlot!=INDEX_NONE||bPauseMenu||bShowHelp||DuelZoom>.01f){Controller->HideTableSignals();return;}
        // Rediseño v1: la flecha de objetivo se dibuja en Slate (DrawTargetArrow); el 3D solo conserva la ficha de turno.
        const FVector2D Token=Duel.Active==0?LocalAnchor()+FVector2D(PortraitRadius+75,-PortraitRadius*.45f):FVector2D(RivalPlateRect(Duel.Active).Min.X-70,RivalPlateRect(Duel.Active).GetCenter().Y);
        Controller->UpdateTableSignals(G.LocalToAbsolute(Token),G.LocalToAbsolute(Token),G.LocalToAbsolute(Token),-1.f);
    }
