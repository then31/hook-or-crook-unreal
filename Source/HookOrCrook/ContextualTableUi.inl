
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
    double AimPickedAt=-100;
    FVector2D AimAnchor(int32 P) const {return P==0?LocalAnchor():SeatCenter(P);}
    void PickAim(int32 P)
    {
        if(Busy()||!AimAllowed(P))return;
        if(HasActionChoice())ChoiceSelected=P;else AimSelected=P;
        AimPickedAt=AnimationTime;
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
        // Mira en vez de curva (16/12/2026): roja si eliges el objetivo principal, amarilla para los demás objetivos.
        // La elegida va entera; la que solo tiene el cursor encima, a medias.
        const bool bMainPick=!HasActionChoice();
        // Al elegir el objetivo de una carta, el principal del disparo sigue marcado en rojo.
        if(!bMainPick&&Duel.Valid(Duel.Target)&&Duel.Alive(Duel.Target)&&Duel.Target!=Duel.Active&&Duel.Target!=Picked&&Duel.Target!=Hover)
            DrawCrosshair(G,E,L+1,TargetMarkCenter(Duel.Target),TargetMarkRadius(Duel.Target),true,10.f);
        if(Picked!=INDEX_NONE&&AimAllowed(Picked))DrawCrosshair(G,E,L+2,TargetMarkCenter(Picked),TargetMarkRadius(Picked),bMainPick,float(AnimationTime-AimPickedAt));
        if(Hover!=INDEX_NONE&&Hover!=Picked)DrawCrosshair(G,E,L+1,TargetMarkCenter(Hover),TargetMarkRadius(Hover),bMainPick,1.f,.5f);
        DrawAimTitle(G,E,L+4);
    }
    // Lo primero que toca hacer, en grande y en el centro, entre los rivales y los mazos (pedido del usuario, 22/12/2026).
    bool bAimTitle=false;double AimTitleAt=-100;
    void TickAimTitle(){if(TableAiming()!=bAimTitle){bAimTitle=!bAimTitle;AimTitleAt=AnimationTime;}}
    void DrawAimTitle(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        const FString Title=HasActionChoice()?Duel.ChoiceTitle:FString(TEXT("Elige tu objetivo"));
        const float Age=float(AnimationTime-AimTitleAt),In=DuelSmooth(Age/.3f),Pop=1.f+.22f*(1.f-In),Beat=.5f+.5f*FMath::Sin(float(AnimationTime)*3.2f);
        float Px=196;while(Px>84&&Measure(Title,Pirata(Px)).X>2300)Px-=4;
        const FSlateFontInfo F=Pirata(Px*Pop);const FVector2D S=Measure(Title,F),C(1920,1078);
        // Sombra suave detrás para que se lea sobre el borde de la mesa.
        for(int32 K=0;K<6;++K)
        {
            const FVector2D B=FVector2D(S.X+420,S.Y+150)*(1.f-K*.11f);
            FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(B,FSlateLayoutTransform(C-B*.5f)),&AimShadeBrush,ESlateDrawEffect::None,Hex(TEXT("0A0404"),.13f*In));
        }
        GlowText(G,E,L+1,Title,F,C.X,C.Y-S.Y*.5f,Hex(TEXT("FFF4DE")),Hex(TEXT("4A0D08")),11,Hex(TEXT("FF4A32")),16+8*Beat,In);
    }
    FSlateRoundedBoxBrush AimShadeBrush{FLinearColor::White,170.f};
    void DrawCompactDecision(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        // Rediseño v1, etapa 4: barra de turno arriba a la izquierda y tu retrato; las indicaciones van al panel de acción.
        DrawTurnBar(G,E,L);
        DrawPlayerArea(G,E,L);
    }
