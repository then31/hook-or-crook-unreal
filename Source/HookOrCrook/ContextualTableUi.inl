
    FVector2D AimMouse=FVector2D(1920,1050);
    int32 AimSelected=INDEX_NONE;
    bool bFeedExpanded=false;
    bool TableAiming() const
    {
        return bDuel&&IsLocalDecision()&&InspectSlot==INDEX_NONE&&
            ((HasActionChoice()&&ChoiceIsPlayer())||Duel.Phase==EHookDuelPhase::ChooseTarget||Duel.Phase==EHookDuelPhase::BiteTarget);
    }
    bool AimAllowed(int32 P) const
    {
        if(!TableAiming()||!Duel.Valid(P))return false;
        if(HasActionChoice())return Duel.ChoiceOptions.Contains(P);
        return Duel.Phase==EHookDuelPhase::ChooseTarget?Duel.LegalPrimary(LocalPlayer,P):Duel.Alive(P)&&P!=LocalPlayer;
    }
    int32 AimAt(FVector2D P) const
    {
        const int32 Other=RivalAt(P);
        if(AimAllowed(Other))return Other;
        if((P-LocalAnchor()).Size()<PortraitRadius+10&&AimAllowed(0))return 0;
        return INDEX_NONE;
    }
    int32 PickedAim() const {return HasActionChoice()?ChoiceSelected:AimSelected;}
    FVector2D AimAnchor(int32 P) const {return P==0?LocalAnchor():SeatCenter(P);}
    void PickAim(int32 P)
    {
        if(Busy()||!AimAllowed(P))return;
        if(HasActionChoice())ChoiceSelected=P;else AimSelected=P;
    }
    void ConfirmTableAim()
    {
        if(Busy()||!AimAllowed(PickedAim()))return;
        if(HasActionChoice())ConfirmActionChoice();
        else if(Duel.ChooseTarget(LocalPlayer,AimSelected))SyncDuel();
    }
    void TableAimClick(FVector2D P,FKey Button)
    {
        if(Busy())return;
        if(Button==EKeys::RightMouseButton)
        {if(HasActionChoice()){if(Duel.CancelChoice(LocalPlayer))SyncDuel();}else AimSelected=INDEX_NONE;return;}
        if(Button!=EKeys::LeftMouseButton)return;
        if(OverPrimary(P)){ConfirmTableAim();return;}
        if(OverSecondary(P)&&HasActionChoice())
        {if(Duel.ChoiceOptional){if(Duel.ChooseAction(LocalPlayer,INDEX_NONE))SyncDuel();}else if(Duel.CancelChoice(LocalPlayer))SyncDuel();return;}
        PickAim(AimAt(P));
    }
    void DrawAimCurve(const FGeometry& G,FSlateWindowElementList& E,int32 L,FVector2D A,FVector2D B,FLinearColor Color) const
    {
        const FVector2D Bend=(A+B)*.5f+FVector2D(-240,-250);
        TArray<FVector2D> Points;
        for(int32 I=0;I<=48;++I){const float T=I/48.f;Points.Add(A*(1-T)*(1-T)+Bend*2*T*(1-T)+B*T*T);}
        auto Glow=Color;Glow.A=.07f;SignalLines(G,E,L,Points,Glow,14);
        Glow.A=.18f;SignalLines(G,E,L+1,Points,Glow,7);
        SignalLines(G,E,L+2,Points,Color,2.5f);
        const FVector2D D=(B-Points[47]).GetSafeNormal(),N(-D.Y,D.X);
        SignalLines(G,E,L+2,{B-D*44+N*25,B,B-D*44-N*25},Color,3);
        const float T=FMath::Frac(float(AnimationTime)*.7f);
        SignalCircle(G,E,L+3,A*(1-T)*(1-T)+Bend*2*T*(1-T)+B*T*T,9,FLinearColor(1,.95f,.73f,1),2);
    }
    void DrawTableAim(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(!TableAiming())return;
        const int32 Hover=AimAt(AimMouse),Picked=PickedAim();
        const auto Gold=SignalGold();
        // Los rivales se resaltan con su placa y su contorno (RivalsUi.inl); aquí solo tu retrato.
        if(AimAllowed(0))
        {
            const auto C=AimAnchor(0);const bool Focus=0==Hover||0==Picked;
            SignalCircle(G,E,L,C,PortraitRadius+16,Focus?Gold:FLinearColor(.4f,.85f,1,.65f),Focus?4.f:2.5f);
            if(Focus)SignalCircle(G,E,L,C,PortraitRadius+30,FLinearColor(1,.7f,.2f,.2f),7);
        }
        const int32 End=Hover!=INDEX_NONE?Hover:Picked;
        const FVector2D B=End==INDEX_NONE?AimMouse:End==0?AimAnchor(0)+FVector2D(0,-PortraitRadius-10):FVector2D(RivalPlateRect(End).GetCenter().X,RivalPlateRect(End).Max.Y+12);
        // Rediseño v1: la curva sale de tu retrato, como la flecha de objetivo.
        DrawAimCurve(G,E,L+1,End==0?FVector2D(1920,1710):LocalAnchor()+FVector2D(0,-PortraitRadius-10),B,End!=INDEX_NONE?Gold:FLinearColor(.45f,.82f,1,.7f));
        SignalText(G,E,L+5,HasActionChoice()?Duel.ChoiceTitle:TEXT("Elige tu objetivo"),FVector2D(1920,790),34,Gold);
    }
    void DrawCompactDecision(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        // Rediseño v1, etapa 4: barra de turno arriba a la izquierda y tu retrato; las indicaciones van al panel de acción.
        DrawTurnBar(G,E,L);
        DrawPlayerArea(G,E,L);
        if(HandChoosing()||HasCardPanel()||TableAiming())return;
        DrawPendingStack(G,E,L);
    }
