
    float PanelReveal=0,ButtonGlow=0;
    int32 SeenActionSerial=0,FlightCard=INDEX_NONE,FlightPlayer=0;
    double ActionFlightTime=-100;
    int32 LastPreviewCard=INDEX_NONE,PreviousStateBits[6]={},LastVisualTurn=INDEX_NONE;
    double StateFxTime[6]={},TurnFxTime=-100,DieFxTime=-100;
    bool bPreviousDieRolling=false;
#if WITH_DEV_AUTOMATION_TESTS
    bool bPolishFxCapture=false;
#endif
    void TickPolish(float Delta)
    {
        const int32 Card=MenuScreen==0?PreviewCardId():INDEX_NONE;
        if(Card!=LastPreviewCard){LastPreviewCard=Card;PanelReveal=0;}
        PanelReveal=FMath::Min(1.f,PanelReveal+Delta*5);
        const bool HoverButton=OverPrimary(AimMouse);
        ButtonGlow=FMath::FInterpTo(ButtonGlow,HoverButton?1.f:0.f,Delta,12);
        const bool Rolling=Controller->IsDieRolling();if(bPreviousDieRolling&&!Rolling)DieFxTime=AnimationTime;bPreviousDieRolling=Rolling;
#if WITH_DEV_AUTOMATION_TESTS
        if(bCleanFeedCapture)LastFeedAt=AnimationTime-3;
        if(bCleanHandHoverCapture&&!HandSelection.IsEmpty()){Hovered=HandSelection.Last();PreviousHover=Hovered;HoverReadTime=1;}
        if(bPolishFxCapture){WoundChanged[1]=AnimationTime-.4;WoundChanged[0]=AnimationTime-.55;StateFxTime[2]=AnimationTime-.4;}
#endif
    }
    void ObservePolish()
    {
        if(Duel.Serial!=SeenActionSerial)
        {
            SeenActionSerial=Duel.Serial;
            if(!Duel.Stack.IsEmpty()&&Duel.Stack.Last().Serial==Duel.Serial)
            {FlightCard=Duel.Stack.Last().Card;FlightPlayer=Duel.Stack.Last().Actor;ActionFlightTime=AnimationTime;}
        }
        if(Duel.Turn!=LastVisualTurn){LastVisualTurn=Duel.Turn;TurnFxTime=AnimationTime;}
        for(int32 P=0;P<Duel.PlayerCount;++P)
        {
            const int32 Bits=(Duel.Poison[P]?1:0)|(Duel.Frozen[P]?2:0)|(Duel.NoTarget[P]?4:0)|(Duel.Shield[P]?8:0);
            if(Bits!=PreviousStateBits[P]){PreviousStateBits[P]=Bits;StateFxTime[P]=AnimationTime;}
        }
    }
    FLinearColor BulletFxColor() const
    {
        switch(Controller->CurrentBulletType())
        {case 4:return FLinearColor(.5f,1,.22f,1);case 5:return FLinearColor(.35f,.8f,1,1);case 6:return FLinearColor(.25f,1,.62f,1);case 0:case 1:case 2:case 3:return FLinearColor(1,.35f,.13f,1);default:return SignalGold();}
    }
    void PolishFrame(const FGeometry& G,FSlateWindowElementList& E,int32 L,FVector2D P,FVector2D Size) const
    {
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(Size+FVector2D(30,30),FSlateLayoutTransform(P+FVector2D(-15,12))),&PanelFill,ESlateDrawEffect::None,FLinearColor(0,0,0,.32f));
        SignalLines(G,E,L+1,{P+FVector2D(28,0),P+FVector2D(Size.X-28,0)},FLinearColor(1,.68f,.2f,.5f),1);
    }
    void DrawPolishSurface(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        // The hand and both discard zones stay inside their approved layout.
        if(DiscardSlotAt(AimMouse)!=INDEX_NONE)
            SignalText(G,E,L,DiscardSlotAt(AimMouse)==0?TEXT("Descarte de balas"):TEXT("Descarte de acciones"),FVector2D(DiscardSlotAt(AimMouse)==0?FHookTableLayout::BulletDiscardCenter().X:FHookTableLayout::ActionDiscardCenter().X,1650),27,FLinearColor(.65f,.7f,.77f,1));
        // Rediseño v1: el botón principal tiene su propio estado de hover (PlayerAreaUi.inl).
    }
    void DrawPolishEffects(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(!bDuel||bPauseMenu||bShowHelp)return;
        for(int32 P=0;P<Duel.PlayerCount;++P)
        {
            const FVector2D C=AimAnchor(P);const float R=P==0?PortraitRadius+8:195;
            const float Hit=float(AnimationTime-WoundChanged[P]);
            if(WoundDelta[P]&&Hit>=0&&Hit<1.25f)
            {
                const float T=Hit/1.25f;auto Color=WoundDelta[P]>0?FLinearColor(1,.22f,.12f,1):FLinearColor(.25f,1,.62f,1);Color.A=(1-T)*.8f;
                SignalCircle(G,E,L,C,R+80*T,Color,2.5f*(1-T)+.5f);
                for(int32 I=0;I<10;++I)
                {
                    const float A=I*2*PI/10;const FVector2D D(FMath::Cos(A),FMath::Sin(A));
                    const FVector2D Q=C+D*(R+25+100*T);
                    if(WoundDelta[P]>0)SignalLines(G,E,L,{Q,Q+D*22*(1-T)},Color,2);
                    else {SignalLines(G,E,L,{Q-FVector2D(9,0),Q+FVector2D(9,0)},Color,1.5f);SignalLines(G,E,L,{Q-FVector2D(0,9),Q+FVector2D(0,9)},Color,1.5f);}
                }
            }
            if(!Duel.Alive(P)){continue;}
            if(Duel.Poison[P]&&AnimationTime-StateFxTime[P]<1.8)for(int32 I=0;I<6;++I)
            {const float T=FMath::Frac(float(AnimationTime)*.28f+I/6.f);const FVector2D Q=C+FVector2D(FMath::Sin(I*2.4f)*R,-R-70*T);SignalCircle(G,E,L,Q,4+8*T,FLinearColor(.5f,1,.22f,(1-T)*.25f),1);}
            if(Duel.Frozen[P])for(int32 I=0;I<8;++I)
            {const float A=I*PI/4;const FVector2D D(FMath::Cos(A),FMath::Sin(A));SignalLines(G,E,L,{C+D*(R-12),C+D*(R+8),C+D*(R+26)+FVector2D(-D.Y,D.X)*10},FLinearColor(.35f,.8f,1,.25f),1.5f);}
            if(Duel.Shield[P])
            {TArray<FVector2D> Arc;for(int32 I=0;I<=30;++I){float A=PI*.12f+I/30.f*PI*.76f;Arc.Add(C+FVector2D(FMath::Cos(A),FMath::Sin(A))*(R+18));}SignalLines(G,E,L,Arc,FLinearColor(.35f,.85f,1,.35f),2);}
            if(Duel.NoTarget[P])SignalCircle(G,E,L,C,R+10,FLinearColor(.67f,.5f,1,.12f),1);
            const float Changed=float(AnimationTime-StateFxTime[P]);
            if(PreviousStateBits[P]&&Changed>=0&&Changed<.9f)SignalCircle(G,E,L,C,R+40*Changed,FLinearColor(.65f,.85f,1,(1-Changed/.9f)*.5f),2);
        }
        const float Flight=float(AnimationTime-ActionFlightTime)/.6f;
        if(FlightCard!=INDEX_NONE&&Flight>=0&&Flight<1&&ActionInspectBrushes.IsValidIndex(FlightCard/4))
        {
            const FVector2D From=FlightPlayer==0?FVector2D(1920,1690):AimAnchor(FlightPlayer)+FVector2D(0,200),To(3015,1000);
            const float T=FHookRevealMotion::Smooth(Flight);const FVector2D Center=FMath::Lerp(From,To,T)+FVector2D(0,-160*FMath::Sin(PI*T));
            const FVector2D Size=FMath::Lerp(FVector2D(190,271),FVector2D(150,209),T);
            FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(Size,FSlateLayoutTransform(Center-Size*.5f)),&ActionInspectBrushes[FlightCard/4],ESlateDrawEffect::NoGamma,FLinearColor(1,1,1,1-FMath::Pow(T,5.f)));
        }
        const float Reveal=Controller->BulletRevealAge()-FHookRevealMotion::Duration;
        if(Controller->CurrentBulletType()!=2&&Reveal>=0&&Reveal<.85f)
        {
            const float T=Reveal/.85f;auto Color=BulletFxColor();Color.A=(1-T)*.8f;
            // Four expanding corner trails leave the printed card readable.
            for(int32 I=0;I<4;++I)
            {const FVector2D Size=FHookTableLayout::BulletDiscardSize();const FVector2D C=FHookTableLayout::BulletDiscardCenter()-Size*.5f+FVector2D(I%2?Size.X:0,I/2?Size.Y:0);const FVector2D D(I%2?1:-1,I/2?1:-1);const FVector2D Q=C+D*35*T;SignalLines(G,E,L,{Q-FVector2D(D.X*45*(1-T),0),Q,Q-FVector2D(0,D.Y*45*(1-T))},Color,2);}
        }
        if(Controller->IsDieRolling())
        {TArray<FVector2D> Arc;for(int32 I=0;I<=24;++I){const float A=AnimationTime*5+I*.1f;Arc.Add(FHookTableLayout::DieCenter()+FVector2D(FMath::Cos(A),FMath::Sin(A))*86);}SignalLines(G,E,L,Arc,FLinearColor(1,.7f,.2f,.65f),1.5f);}
        const float DieAge=float(AnimationTime-DieFxTime);
        if(DieAge>=0&&DieAge<.8f)SignalCircle(G,E,L,FHookTableLayout::DieCenter(),76+38*DieAge,FLinearColor(1,.7f,.2f,(1-DieAge/.8f)*.7f),2);
        // El aviso flotante "TU TURNO" se quitó (12/12/2026): la barra de turno y el log ya dicen de quién es el turno.
        // Rediseño v1, etapa 6: el fin de la partida tiene su propia pantalla (ScreensUi.inl); este recuadro
        // solo queda mientras se lee el registro desde esa pantalla.
        if(Duel.Phase==EHookDuelPhase::Finished&&bVictoryLog)
        {
            // Estilo de las pantallas principales (16/12/2026).
            FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(1620,380),FSlateLayoutTransform(FVector2D(1110,690))),&SetupPanelBrush,ESlateDrawEffect::None,Fill(SetupPanelBrush));
            TextCentered(G,E,L+1,Duel.Winner==0?TEXT("Victoria"):Duel.Winner<0?TEXT("Empate"):TEXT("Fin de la partida"),Pirata(110),FVector2D(1920,800),Duel.Winner==0?UiGold():UiCream());
            SignalLines(G,E,L+1,{FVector2D(1460,880),FVector2D(2380,880)},Hex(TEXT("6A4A26")),2.f);
            TextWrapped(G,E,L+1,CastNames(Duel.Message),Barlow(40,500),FVector2D(1170,910),1500,50,UiBody(),true);
        }
    }
