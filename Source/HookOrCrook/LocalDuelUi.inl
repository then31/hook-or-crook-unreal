    int32 FeedOffset=0,FeedSeen=0,BulletSeenRevision=0;
    // Rediseño v1: el historial se abre con su botón; abierto, ocupa un panel bajo los botones de arriba.
    bool OverFeed(FVector2D P) const {return FeedShown()&&FeedRect().IsInside(P);}
    bool bDuel=false,bDuelPendingShot=false,bDuelRecycling=false;
    FHookLocalDuel Duel;
    static constexpr int32 LocalPlayer=0;
    FHookDuelPlayerView PlayerView;
    float RivalDelay=1.25f,RivalDelayTotal=1.25f;
    // Solo pruebas (HookOrCrook.QA autoplayN): un bot juega también tu asiento, deprisa, para ver partidas enteras.
    bool bAutoPlay=false;float AutoPlaySpeed=6;
    bool IsLocalDecision() const {return Duel.DecisionPlayer()==LocalPlayer&&!bAutoPlay;}
    bool CanUseDuelPrimary() const {return !bDuel||Duel.Phase==EHookDuelPhase::Finished||(IsLocalDecision()&&Duel.Phase!=EHookDuelPhase::ChooseTarget&&Duel.Phase!=EHookDuelPhase::DiscardChoice&&Duel.Phase!=EHookDuelPhase::BiteTarget&&Duel.Phase!=EHookDuelPhase::ActionChoice);}
    int32 DuelSeenRecycle=0;
    float DuelRecycleTime=0,DuelRewindEnd=0;
    bool bDuelShuffleStarted=false;
    bool DuelBusy() const {return bDuel&&(bDuelPendingShot||bDuelRecycling||Controller->IsDieRolling()||!Duel.RollFaces.IsEmpty()||Duel.Phase==EHookDuelPhase::Revealing||Controller->IsBulletRestocking());}
    // @#$%!: el motor cuenta las explosiones y la mesa las muestra (ilustración, onda, sonido y un golpe de cámara).
    // Nadie decide nada hasta que se ve quién ha quedado herido.
    int32 BlastSeen=0;double BlastAt=-100;
    float BlastAge() const {return float(AnimationTime-BlastAt);}
    bool BlastHolding() const {return bDuel&&BlastAge()<1.6f;}
    void SyncDuel()
    {
        ObserveVisualChanges();ObservePolish();ObserveStack();ObserveTurn();AutoAdvanceWait=0;
        if(Duel.BulletRevision!=BulletSeenRevision){BulletSeenRevision=Duel.BulletRevision;Controller->RefreshBulletRulesPresentation();}
        if(Duel.Phase==EHookDuelPhase::ActionChoice||Duel.Phase==EHookDuelPhase::Response||Duel.Phase==EHookDuelPhase::Finished){State.Cancel();InspectSlot=INDEX_NONE;}
        ChoicePage=0;ChoiceSelected=INDEX_NONE;AimSelected=INDEX_NONE;HandSelection.Reset();
        // Con una sola opción posible queda elegida: solo falta confirmar.
        if(HasActionChoice()&&Duel.ChoiceOptions.Num()==1&&Duel.Choice!=FHookLocalDuel::EChoice::PoisonDraw)ChoiceSelected=Duel.ChoiceOptions[0];
        if(TableAiming()&&!HasActionChoice())
        {int32 Only=INDEX_NONE,Count=0;for(int32 P=0;P<Duel.PlayerCount;++P)if(AimAllowed(P)){Only=P;++Count;}if(Count==1)AimSelected=Only;}
        if(Duel.EventSerial!=FeedSeen)LastFeedAt=AnimationTime;
        if(FeedOffset>0)FeedOffset+=FMath::Max(0,Duel.EventSerial-FeedSeen);
        FeedSeen=Duel.EventSerial;FeedOffset=FMath::Clamp(FeedOffset,0,FMath::Max(0,Duel.Events.Num()-1));
        State.Target=INDEX_NONE;RivalDelay=RivalDelayTotal=FHookUiAdvancePolicy::RivalDelay(Duel,LocalPlayer);
        if(Duel.Phase==EHookDuelPhase::BiteTarget)State.Cancel();
        if(!Duel.PublicDiscards.IsEmpty())
        {const TArray<int32> Now=HoldChainDiscards(Duel.PublicDiscards);if(!Now.IsEmpty())Controller->DiscardActionHand(Now);DiscardRemaining=FMath::Max(DiscardRemaining,.65f+Duel.PublicDiscards.Num()*.055f);Duel.PublicDiscards.Reset();}
        if(Duel.Blasts!=BlastSeen){BlastSeen=Duel.Blasts;BlastAt=AnimationTime;Controller->StartBlast();}
        if(Duel.Recycles!=DuelSeenRecycle)
        {
            SettleChain(); // el descarte vuelve entero al mazo, también lo retenido
            DuelSeenRecycle=Duel.Recycles;bDuelRecycling=true;DuelRecycleTime=0;bDuelShuffleStarted=false;
            DuelRewindEnd=FHookRevealMotion::RewindDuration+.08f+FMath::Max(0,Controller->ActionDiscardIds.Num()-1)*FHookRevealMotion::RewindStagger;
            Controller->StartActionRestock();
        }
        Deal.bStarted=true;Deal.bDealing=false;Deal.bRestocking=false;
        Deal.DrawPile=Duel.Draw;
        // Keep the discard snapshot until its rewind has actually completed.
        if(!bDuelRecycling)Deal.Discard=SettledDiscard();
        PlayerView=Duel.ViewFor(LocalPlayer);State.Hand=PlayerView.OwnHand;
        // Only cards still returning from the discard wait; existing hand cards remain visible.
        if(bDuelRecycling)for(int32 Id:Controller->ActionDiscardIds)State.Hand.Remove(Id);
        if(!State.Hand.Contains(State.SelectedCard))State.SelectedCard=INDEX_NONE;
        if(!State.Hand.Contains(Hovered))Hovered=INDEX_NONE;
        DiscardRemaining=FMath::Max(DiscardRemaining,.7f);
    }
    void StartDuel()
    {
        DropChain();
        Controller->ResetMatchPresentation();
        int32 Seed=GetTypeHash(FGuid::NewGuid());
        FParse::Value(FCommandLine::Get(),TEXT("HookMatchSeed="),Seed);
        Controller->GetBulletRulesState()=FHookBulletDeckState(Seed^65537);
        UE_LOG(LogTemp,Display,TEXT("HOC_MATCH seed=%d players=%d difficulty=%d rules=v0.5-simulation-port-20261005"),Seed,BotCount+1,BotDifficulty);
        Duel=FHookLocalDuel(Seed,BotCount+1,BotDifficulty);Duel.Bullets=&Controller->GetBulletRulesState();BulletSeenRevision=0;MenuScreen=0;bDuel=true;ResetFalls();bVictoryLog=false;bDuelPendingShot=false;bDuelRecycling=false;DuelSeenRecycle=0;InspectSlot=INDEX_NONE;
        for(int32 P=0;P<6;++P){PreviousWounds[P]=WoundDelta[P]=0;WoundChanged[P]=-100;PreviousNoTarget[P]=false;NoTargetLost[P]=-100;}PreviousTarget=INDEX_NONE;AimChanged=-100;LastVisualTurn=INDEX_NONE;DieFxTime=-100;for(int32 P=0;P<6;++P){PreviousStateBits[P]=0;StateFxTime[P]=-100;}
        FeedOffset=FeedSeen=0;bFeedExpanded=false;FeedSlide=0;bLogHidden=true;ResetStackView();TableRow.Reset();ResetRecap();BlastSeen=0;BlastAt=-100;bEndRequested=false;bShowHelp=false;bPauseMenu=false;HandSelection.Reset();State.Cancel();SyncDuel();ResetSounds();ResetDuelView();
    }
    void ExitDuel()
    {
        DropChain();
        Controller->ResetMatchPresentation();MenuScreen=1;MenuFocus=0;bDuel=false;bDuelPendingShot=false;bDuelRecycling=false;
        Deal=FHookInitialDealState(2,GetTypeHash(FGuid::NewGuid()));State.Cancel();State.Hand.Reset();Hovered=INDEX_NONE;InspectSlot=INDEX_NONE;
        SoundQueue.Reset();Sfx(TEXT("UiBack"),.6f); // lo pendiente de la partida cerrada ya no suena
    }
    float HoverHold=0;int32 HoverHoldKey=INDEX_NONE;static constexpr float HoverHoldMax=4.f;
    void TickDuel(float Delta)
    {
        if(!bDuel||bShowHelp||bPauseMenu)return;
        if(bEndRequested&&PlayToEnd())return;
        if(!Controller->IsDieRolling()&&!Duel.RollFaces.IsEmpty())
        {if(Controller->ShowRuleDie(Duel.RollFaces[0]))Duel.RollFaces.RemoveAt(0);}
        if(bDuelRecycling)
        {
            DuelRecycleTime+=Delta;
            if(!bDuelShuffleStarted&&DuelRecycleTime>=DuelRewindEnd){bDuelShuffleStarted=true;Controller->ShuffleActions();}
            if(DuelRecycleTime>=DuelRewindEnd+FHookShuffleMotion::Duration+.08f)
            {Controller->FinishActionRestock();Controller->ReconcileActionDiscard(SettledDiscard());bDuelRecycling=false;SyncDuel();}
        }
        if(bDuelPendingShot&&!Controller->IsBulletRestocking())
        {
            bDuelPendingShot=false;
            if(!Controller->RevealBullet()){Duel.Phase=EHookDuelPhase::Attack;Duel.Message=TEXT("No se pudo revelar la bala. Vuelve a intentarlo.");SyncDuel();return;}
        }
        if(Duel.Phase==EHookDuelPhase::Revealing&&!bDuelPendingShot&&!Controller->IsBulletRestocking()&&!Controller->IsBulletRevealing())
        {Duel.BulletReady(Controller->CurrentBulletType());SyncDuel();}
        // Advance only the bot who owns the current decision.
        // Con el ratón sobre el historial o las acciones pendientes el bot espera para que leas, pero como mucho
        // HoverHoldMax por decisión: tras pulsar un botón el ratón suele quedar ahí y el juego parecía colgado.
        // En una ronda de respuestas cuenta la ronda entera, no cada jugador que pasa.
        const int32 HoverKey=(FHookUiAdvancePolicy::SharedWait(Duel)?0:Duel.DecisionPlayer()+1)*64+int32(Duel.Phase)+Duel.Stack.Num()*4096;
        if(HoverKey!=HoverHoldKey){HoverHoldKey=HoverKey;HoverHold=0;}
        bool Reading=OverFeed(AimMouse)||OverStack(AimMouse);
        if(Reading&&!IsLocalDecision()){HoverHold+=Delta;if(HoverHold>HoverHoldMax)Reading=false;}
        if(!Busy()&&!IsLocalDecision()&&Duel.Phase!=EHookDuelPhase::Finished&&InspectSlot==INDEX_NONE&&!Reading&&!BlastHolding()&&!RevealHolding()&&!ChainBlocksShot())
        {
            RivalDelay-=Delta*TablePace();
            if(RivalDelay<=0)
            {
                const int32 Rival=Duel.DecisionPlayer();
                const int32 Id=Duel.BotCard(Rival);
                if(Id!=INDEX_NONE){Duel.Play(Rival,Id);SyncDuel();return;}
                AdvanceDuel(Rival);
            }
        }
    }
    void DuelPrimary()
    {
        if(Busy()||Controller->IsBulletRevealing()||Controller->IsBulletRestocking())return;
        if(!bDuel||Duel.Phase==EHookDuelPhase::Finished){StartDuel();return;}
        if(IsLocalDecision()){Sfx(TEXT("UiClick"),.5f);AdvanceDuel(LocalPlayer);}
    }
    void AdvanceDuel(int32 Player)
    {
        if(Busy()||Player!=Duel.DecisionPlayer()||Controller->IsBulletRevealing()||Controller->IsBulletRestocking())return;
        if(Duel.Phase==EHookDuelPhase::ChooseTarget||Duel.Phase==EHookDuelPhase::BiteTarget)
        {if(Player!=LocalPlayer||bAutoPlay)Duel.ChooseTarget(Player,Duel.BotTarget(Player));SyncDuel();return;}
        if(Duel.Phase==EHookDuelPhase::Attack||Duel.Phase==EHookDuelPhase::ExtraShot)
        {
            if(Controller->RemainingBullets()==0)
            {if(!Controller->RestockBullets())return;bDuelPendingShot=true;}
            else if(!Controller->RevealBullet())return;
            Duel.BeginShot(Player);SyncDuel();return;
        }
        if(Duel.Phase==EHookDuelPhase::Defense)
        {
            Duel.Resolve(Player);
            SyncDuel();return;
        }
        const EHookDuelPhase Was=Duel.Phase;const int32 Cards=Duel.Stack.Num(),Seen=Duel.EventSerial;
        Duel.Continue(Player);
        // Alguien pasó y no cambió nada en la mesa: no hay animación que esperar antes del siguiente.
        const bool Quiet=(Was==EHookDuelPhase::Response||Was==EHookDuelPhase::RevealResponse)&&Duel.Phase==Was&&Duel.Stack.Num()==Cards&&Duel.EventSerial==Seen;
        SyncDuel();if(Quiet)DiscardRemaining=0;
    }
    FString DuelPrimaryLabel() const
    {
        if(!bDuel)return TEXT("Iniciar partida");
        if(!IsLocalDecision()&&(Duel.Phase==EHookDuelPhase::Response||Duel.Phase==EHookDuelPhase::RevealResponse))return TEXT("Esperando respuestas…");
        if(Duel.Phase!=EHookDuelPhase::Finished&&!IsLocalDecision())return FString::Printf(TEXT("Esperando a %s…"),*Who(Duel.DecisionPlayer()));
        switch(Duel.Phase)
        {
        case EHookDuelPhase::AwaitTurn:return TEXT("Comenzar mi turno");
        case EHookDuelPhase::StartStates:return TEXT("Resolver estados");
        case EHookDuelPhase::BiteTarget:return TEXT("Elige otro jugador arriba");
        case EHookDuelPhase::DiscardChoice:return TEXT("Elige una carta de tu mano");
        case EHookDuelPhase::ChooseTarget:return TEXT("Selecciona un rival arriba");
        case EHookDuelPhase::Attack:return TEXT("Revelar bala");
        case EHookDuelPhase::Revealing:return bDuelPendingShot?TEXT("Recargando balas..."):TEXT("Revelando bala...");
        case EHookDuelPhase::AwaitDefense:return TEXT("Preparar defensa");
        case EHookDuelPhase::Defense:return TEXT("Resolver efecto de la bala");
        // El último defensor confirma el resultado aunque el turno sea de otro: ahí no es "tu" turno el que termina.
        case EHookDuelPhase::Result:return Duel.Active==LocalPlayer?TEXT("Terminar turno"):TEXT("Continuar");
        case EHookDuelPhase::Response:return TEXT("Pasar respuesta");
        case EHookDuelPhase::RevealResponse:return TEXT("Pasar respuesta a la bala");
        case EHookDuelPhase::Retaliation:return TEXT("Terminar respuesta al daño");
        case EHookDuelPhase::GlobalResponse:return TEXT("Aceptar daño inevitable");
        case EHookDuelPhase::ExtraShot:return TEXT("Revelar bala adicional");
        case EHookDuelPhase::ActionChoice:return TEXT("Completa la selección");
        default:return TEXT("Nueva partida");
        }
    }
    void DrawDuelControls(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(bDuel)
        {
            DrawMatchFeed(G,E,L+12);
        }
        if(bDuel)DrawCompactDecision(G,E,L+1);
        if(bDuel)DrawLastPlayedTarget(G,E,L+1);
    }
    // Instrucción y botones de la derecha; aparte para que no se muevan cuando la cámara se acerca al duelo.
    void DrawMainAction(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(HandChoosing())return;
        if(HasCardPanel()||(HasActionChoice()&&!ChoiceIsPlayer()))return;
        // Rediseño v1, etapa 4: panel de acción con fase, instrucción, botón principal y secundario.
        const bool Enabled=(TableAiming()?AimAllowed(PickedAim()):CanUseDuelPrimary())&&!Busy()&&!Controller->IsBulletRevealing()&&!Controller->IsBulletRestocking();
        const FString Secondary=TableAiming()&&HasActionChoice()?(Duel.ChoiceOptional?TEXT("Continuar sin añadir otro"):TEXT("Cancelar")):TEXT("");
        // Panel limpio (15/12/2026): sin rótulo de fase (ya está en la barra de turno). Si esperas a otro, solo el botón
        // "Esperando a <nombre>…"; si decides tú (o apuntas), la instrucción concreta encima del botón.
        const bool BandBusy=RightBandBusy(),Waiting=bDuel&&Duel.Phase!=EHookDuelPhase::Finished&&!IsLocalDecision()&&!TableAiming();
        DrawActionPanel(G,E,L+1,FString(),BandBusy||Waiting?FString():PanelInstruction(),PrimaryLabel(),Enabled,Secondary,!Busy());
    }

    void DrawMatchFeed(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        // El cajón se dibuja más allá del borde para ocultar su borde izquierdo: se recorta al área del juego
        // para que no asome sobre las franjas negras de la ventana.
        const FVector2D A=G.LocalToAbsolute(FVector2D(0,0)),B=G.LocalToAbsolute(FVector2D(3840,2160));
        E.PushClip(FSlateClippingZone(FSlateRect(A.X,A.Y,B.X,B.Y)));
        DrawCleanFeed(G,E,L);
        E.PopClip();
    }
