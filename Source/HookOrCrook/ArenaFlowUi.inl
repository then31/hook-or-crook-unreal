
    bool bManualControl=false,bShowHelp=false;
    float AutoAdvanceWait=0,HoverReadTime=0;
    int32 PreviousHover=INDEX_NONE;
    // Las cartas que cancela Outlawed no desaparecen (pedido del usuario, 22/12/2026): se quedan en su sitio de la cadena,
    // en gris, hasta que la cadena termina y se ha podido leer.
    struct FStackItem {FHookLocalDuel::FActionEntry Entry;bool bCut=false,bDone=false;};
    TArray<FHookLocalDuel::FActionEntry> StackSeen,StackCut,StackDone; // en la cadena, anuladas y ya resueltas
    bool bStackResolving=false;
    int32 StackEventSeen=0,StackTurn=INDEX_NONE;double StackDoneAt=-100;
    void ResetStackView(){StackSeen.Reset();StackCut.Reset();StackDone.Reset();bStackResolving=false;StackEventSeen=Duel.EventSerial;StackTurn=Duel.Turn;StackDoneAt=-100;}
    void ObserveStack()
    {
        const bool Fresh=StackSeen.IsEmpty()&&!bStackResolving&&!Duel.Stack.IsEmpty();
        // Empieza otra cadena en la mesa: lo que quedara de la anterior sale ya hacia el descarte.
        if(Fresh&&!HeldDiscards.IsEmpty()&&!bDuelOpen&&!RevealCovering())LaunchChain(false);
        if(Duel.Turn!=StackTurn||Fresh){StackCut.Reset();StackDone.Reset();}
        for(const auto& Entry:Duel.Stack)ChainCards.AddUnique(Entry.Card);
        StackTurn=Duel.Turn;const bool Had=!StackSeen.IsEmpty();FHookLocalDuel::FActionEntry Last{};
        for(int32 I=FMath::Max(0,Duel.Events.Num()-FMath::Max(0,Duel.EventSerial-StackEventSeen));I<Duel.Events.Num();++I)
        {
            // Se resuelve siempre la última; si era Outlawed, la que apuntaba queda anulada (dos Outlawed seguidos se llaman igual).
            const FString& Kind=Duel.Events[I].Kind;
            if(Kind==TEXT("RESUELVE")&&!StackSeen.IsEmpty()){Last=StackSeen.Pop();StackDone.Add(Last);}
            if(Kind!=TEXT("CANCELADA")||Last.Targets.IsEmpty())continue;
            const int32 K=StackSeen.IndexOfByPredicate([&](const FHookLocalDuel::FActionEntry& B){return B.Serial==Last.Targets[0];});
            if(K!=INDEX_NONE){StackCut.Add(StackSeen[K]);StackSeen.RemoveAt(K);}
        }
        StackEventSeen=Duel.EventSerial;
        if((Had||bStackResolving)&&Duel.Stack.IsEmpty())StackDoneAt=AnimationTime;
        bStackResolving=Duel.ResolvingCard!=INDEX_NONE;
        StackSeen=Duel.Stack;
    }
    TArray<FStackItem> StackView() const
    {
        TArray<FStackItem> Out;for(const auto& Entry:Duel.Stack)Out.Add({Entry,false,false});
        if(!Duel.Stack.IsEmpty()||Duel.ResolvingCard!=INDEX_NONE||AnimationTime-StackDoneAt<ChainHold()+.1f)
        {for(const auto& Entry:StackCut)Out.Add({Entry,true,false});for(const auto& Entry:StackDone)Out.Add({Entry,false,true});}
        Out.Sort([](const FStackItem& X,const FStackItem& Y){return X.Entry.Serial<Y.Entry.Serial;});
        return Out;
    }
    // Con la franja derecha ocupada (detalle o pila), el panel de acción no dibuja fase ni instrucción: irían debajo.
    bool RightBandBusy() const {return PreviewCardId()!=INDEX_NONE||StackShown();}
    bool OverStack(FVector2D P) const {return TableCardAt(P)!=INDEX_NONE;}
    bool ReadingTable() const {return BlastHolding()||RevealHolding()||bShowHelp||bPauseMenu||OverFeed(AimMouse)||InspectSlot!=INDEX_NONE||HasCardPanel()||Hovered!=INDEX_NONE||OverStack(AimMouse);}
    void ToggleManual(){bManualControl=!bManualControl;AutoAdvanceWait=0;}
    bool FlowClick(FVector2D P)
    {
        if(bShowHelp){bShowHelp=false;return true;}
        if(bPauseMenu){PauseActivate(PauseAt(P));return true;}
        if(OverPauseButton(P)){SetPause(true);return true;}
        if(InspectSlot!=INDEX_NONE)return false;
        if(OverStack(P))return true; // se lee al pasar el ratón; el clic no hace nada más
        return false;
    }
    int32 PreviewCardId() const
    {
        if(HasCardPanel())return State.SelectedCard;
        if(!bShowHelp&&!bPauseMenu&&!TableAiming()&&(!HasActionChoice()||HandChoosing())&&InspectSlot==INDEX_NONE&&HoverReadTime>=.25f&&State.Hand.Contains(Hovered))return Hovered;
        return INDEX_NONE;
    }
    void TickAssistance(float Delta)
    {
        HoverReadTime=Hovered==PreviousHover?HoverReadTime+Delta:0;PreviousHover=Hovered;
        // Eliminado y sin nada que decidir: confirmar el resultado del disparo no tiene opciones, así que no se le pide
        // (salvo en avance manual). Solo toca la presentación; la regla de quién confirma sigue en el estado del duelo.
        if(bDuel&&!bManualControl&&!Busy()&&!Duel.Alive(LocalPlayer)&&Duel.Phase==EHookDuelPhase::Result&&IsLocalDecision())
        {AutoAdvanceWait+=Delta*TablePace();if(AutoAdvanceWait>=.5f){AutoAdvanceWait=0;AdvanceDuel(LocalPlayer);}return;}
        if(!bDuel||Busy()||ReadingTable()||!FHookUiAdvancePolicy::CanAdvance(Duel,LocalPlayer,bManualControl)){AutoAdvanceWait=0;return;}
        AutoAdvanceWait+=Delta*TablePace();
        if(AutoAdvanceWait>=FHookUiAdvancePolicy::Delay(Duel))
        {
            AutoAdvanceWait=0;
            if(Duel.Phase==EHookDuelPhase::ChooseTarget){if(Duel.ChooseTarget(LocalPlayer,FHookUiAdvancePolicy::OnlyTarget(Duel,LocalPlayer)))SyncDuel();}
            else AdvanceDuel(LocalPlayer);
        }
    }
    void DrawFlowTools(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        const auto Gold=SignalGold();
        DrawPauseButton(G,E,L);
        // Etapa 7: con el duelo de espectador abierto, su barra "Sigue solo en N s" reemplaza a este aviso.
        if(AutoAdvanceWait>0&&SpectatorAlpha<=0&&FHookUiAdvancePolicy::Delay(Duel)>.2f)
        {
            SignalText(G,E,L+1,TEXT("Sin respuestas · continuando"),FVector2D(3360,2098),30,Gold);
            SignalLines(G,E,L+1,{FVector2D(2976,2136),FVector2D(2976+768*FMath::Clamp(AutoAdvanceWait/FHookUiAdvancePolicy::Delay(Duel),0.f,1.f),2136)},Gold,3);
        }
    }
    void DrawFlowHelp(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(!bShowHelp)return;
        // Estilo de las pantallas principales (16/12/2026): mismo panel y título que la pausa; tecla en dorado y qué hace.
        DrawModalFrame(G,E,L,FBox2D(FVector2D(760,280),FVector2D(3080,1900)),.85f);
        GlowText(G,E,L+2,TEXT("Ayuda y controles"),Pirata(120),1920,300,UiCream(),Hex(TEXT("4A0D08")),10,Hex(TEXT("FF6A2A")),16,1.f);
        TextCentered(G,E,L+2,TEXT("Tu turno, a tu ritmo"),Barlow(42,500),FVector2D(1920,520),Hex(TEXT("D9C3A0")));
        struct FRow{const TCHAR* Key;const TCHAR* What;};
        const FRow Rows[]={
            {TEXT("Cursor"),TEXT("Pasa sobre una carta para leerla; clic para seleccionarla.")},
            {TEXT("Enter"),TEXT("Jugar la carta seleccionada o confirmar un objetivo.")},
            {TEXT("Espacio"),TEXT("Continuar cuando no hay una selección pendiente.")},
            {TEXT("1–5"),TEXT("Seleccionar rival.")},
            {TEXT("Esc · clic derecho"),TEXT("Cancelar cuando sea posible.")},
            {TEXT("Cadena de cartas"),TEXT("Pasa sobre una carta para leer su efecto y ver a quién apunta.")},
            {TEXT("F"),TEXT("Alternar avance asistido y control manual. Asistido solo avanza si no tienes cartas legales para responder.")},
            {TEXT("L"),TEXT("Mostrar u ocultar el historial (también con su pestaña a la izquierda).")},
            {TEXT("Esc · P"),TEXT("Pausa.")},
            {TEXT("Descartes"),TEXT("Clic o Espacio para marcar; Enter confirma.")}};
        const FSlateFontInfo KeyF=Barlow(36,700),WhatF=Barlow(36,500);
        float Y=620;
        for(const FRow& R:Rows)
        {
            const FVector2D KS=Measure(R.Key,KeyF);TextAt(G,E,L+2,R.Key,KeyF,FVector2D(1500-KS.X,Y),UiGold());
            Y=TextWrapped(G,E,L+2,R.What,WhatF,FVector2D(1560,Y),1400,46,UiBody())+50;
        }
        TextCentered(G,E,L+2,TEXT("Objetivos, descartes, veneno y revelación de balas requieren tu decisión."),Barlow(34,500),FVector2D(1920,1760),Hex(TEXT("D9C3A0")));
        TextCentered(G,E,L+2,TEXT("Cerrar: F1, Esc o clic"),SpacedBarlow(30,700),FVector2D(1920,1840),UiMuted());
    }
