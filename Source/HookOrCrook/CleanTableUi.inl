
    bool bPauseMenu=false;
    int32 PauseFocus=0;
    TArray<int32> HandSelection;
    double LastFeedAt=-100;
#if WITH_DEV_AUTOMATION_TESTS
    bool bCleanFeedCapture=false,bCleanHandHoverCapture=false;
#endif
    static FVector2D LocalAnchor(){return PortraitCenter();} // rediseño v1: tu retrato (PlayerAreaUi.inl)
    bool HandChoosing() const {return bDuel&&FHookHandSelectionPolicy::Active(Duel,LocalPlayer);}
    bool HandChoiceReady() const {return HandChoosing()&&FHookHandSelectionPolicy::CanConfirm(Duel,LocalPlayer,HandSelection);}
    void ToggleHandChoice(int32 Id)
    {
        if(Busy()||!FHookHandSelectionPolicy::Allowed(Duel,LocalPlayer,Id))return;
        if(HandSelection.Contains(Id))HandSelection.Remove(Id);
        else if(HandSelection.Num()<FHookHandSelectionPolicy::Maximum(Duel,LocalPlayer))HandSelection.Add(Id);
    }
    void ConfirmHandChoice()
    {
        if(!Busy()&&HandChoiceReady()&&FHookHandSelectionPolicy::Commit(Duel,LocalPlayer,HandSelection))SyncDuel();
    }
    void HandChoiceClick(FVector2D P,FVector2D Screen,FKey Button)
    {
        if(Button==EKeys::RightMouseButton){HandSelection.Reset();return;}
        if(Button!=EKeys::LeftMouseButton)return;
        if(OverPrimary(P)){ConfirmHandChoice();return;}
        if(OverSecondary(P)){HandSelection.Reset();return;}
        ToggleHandChoice(DuelHandShown()?MomentCardAt(P):Controller->PickPhysicalCard(Screen));
    }
    void FocusHandChoice(int32 Direction)
    {
        if(State.Hand.IsEmpty())return;
        int32 I=State.Hand.IndexOfByKey(Hovered);
        I=I==INDEX_NONE?(Direction>0?0:State.Hand.Num()-1):(I+Direction+State.Hand.Num())%State.Hand.Num();
        Hovered=State.Hand[I];PreviousHover=Hovered;HoverReadTime=1;
    }
    void DrawInlineHandChoice(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        const int32 Max=FHookHandSelectionPolicy::Maximum(Duel,LocalPlayer);
        const bool Optional=FHookHandSelectionPolicy::Optional(Duel);
        // Rediseño v1, etapa 4: la elección en la mano usa el mismo panel de acción.
        const FString Ask=Optional?FString::Printf(TEXT("Puedes descartar hasta %d %s"),Max,Max==1?TEXT("carta"):TEXT("cartas")):FString::Printf(TEXT("Elige %d %s de tu mano"),Max,Max==1?TEXT("carta"):TEXT("cartas"));
        const bool Ready=HandChoiceReady()&&!Busy();
        DrawActionPanel(G,E,L,PhaseTitle(),FString::Printf(TEXT("%s · %d de %d"),*Ask,HandSelection.Num(),Max),Optional&&HandSelection.IsEmpty()?TEXT("Continuar sin descartar"):TEXT("Confirmar descarte"),Ready,TEXT("Limpiar selección"),!HandSelection.IsEmpty());
        if(HandTop<=0)DrawHandBadges(G,E,L+2);
    }
    void DrawHandBadges(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        const auto Gold=SignalGold();
        for(int32 I=0;I<State.Hand.Num();++I)
        {
            const int32 Selected=HandSelection.IndexOfByKey(State.Hand[I]);if(Selected==INDEX_NONE)continue;
            const auto Pose=FHookHandFanLayout::Get(I,LayoutCount(),CardLift(State.Hand[I]));
            const FVector2D N(FMath::Sin(Pose.Angle),-FMath::Cos(Pose.Angle));
            const FVector2D C=Pose.Center+N*(Pose.Size.Y*.5f-32);
            FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(66,66),FSlateLayoutTransform(C-FVector2D(33,33))),&OpponentCircle,ESlateDrawEffect::None,Gold);
            SignalText(G,E,L+1,FString::FromInt(Selected+1),C,32,FLinearColor(.015f,.015f,.018f,1));
        }
    }
    void DrawPersonalZone(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        const FVector2D C=LocalAnchor();
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(208,208),FSlateLayoutTransform(C-FVector2D(104,104))),&OpponentCircle,ESlateDrawEffect::None,FLinearColor(.009f,.014f,.022f,1));
        SignalCircle(G,E,L+1,C,104,FLinearColor(.36f,.38f,.42f,.65f),1.5f);
        SignalText(G,E,L+1,TEXT("TÚ"),C,39,FLinearColor(.9f,.92f,.95f,1));
        if(Duel.DecisionPlayer()==0&&Duel.Phase!=EHookDuelPhase::Finished)SignalCircle(G,E,L+1,C,112,FLinearColor(.4f,.8f,1,.85f),2);
        DrawWounds(G,E,L+1,C+FVector2D(0,158),0);
        SignalText(G,E,L+1,FString::Printf(TEXT("%d cartas"),PlayerView.OwnHand.Num()),C+FVector2D(0,225),29,FLinearColor(.76f,.8f,.86f,1));
        int32 N=0;auto Icon=[&](bool Show,int32 Kind,FLinearColor Color){if(Show){SignalIcon(G,E,L+1,C+FVector2D(-110+N*72,-167),Kind,Color,22);++N;}};
        Icon(Duel.Frozen[0]>0,1,FLinearColor(.4f,.85f,1,1));Icon(Duel.Poison[0],4,FLinearColor(.6f,.9f,.3f,1));Icon(Duel.NoTarget[0],3,FLinearColor(.7f,.6f,1,1));Icon(Duel.Shield[0],2,FLinearColor(.4f,.85f,1,1));
        if((AimMouse-C).Size()<115)SignalText(G,E,L+2,FString::Printf(TEXT("%d de 4 heridas"),Duel.Wounds[0]),C+FVector2D(0,-245),27,FLinearColor(.8f,.84f,.9f,1));
        if(Duel.Target==0)SignalIcon(G,E,L+1,C+FVector2D(-153,0),0,FLinearColor(1,.36f,.22f,1),27);
    }
    void DrawCleanFeed(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        // Cajón del historial (pedido del usuario, 16/12/2026): la pestaña siempre asoma en el borde izquierdo
        // y el panel entra deslizándose al pulsarla (o con L). Empieza cerrado en cada partida.
        if(FeedTabShown())
        {
            const FBox2D T=HistoryButtonRect();const bool Hover=T.IsInside(AimMouse)||bFeedExpanded;
            const FSlateBrush& Brush=Hover?FeedTabHoverBrush:FeedTabBrush;
            FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(T.GetSize()+FVector2D(20,0),FSlateLayoutTransform(T.Min-FVector2D(20,0))),&Brush,ESlateDrawEffect::None,Fill(Brush));
            const FVector2D C=T.GetCenter()+FVector2D(0,-34);const FLinearColor Stroke=Hex(TEXT("E8C98A"));
            SignalLines(G,E,L+3,{C+FVector2D(-16,-14),C+FVector2D(16,-14)},Stroke,4.5f);
            SignalLines(G,E,L+3,{C+FVector2D(-16,0),C+FVector2D(16,0)},Stroke,4.5f);
            SignalLines(G,E,L+3,{C+FVector2D(-16,14),C+FVector2D(4,14)},Stroke,4.5f);
            const FVector2D A=T.GetCenter()+FVector2D(0,46);const float D=bFeedExpanded?-1.f:1.f; // flecha: hacia dentro o hacia fuera
            SignalLines(G,E,L+3,{A+FVector2D(-8*D,-16),A+FVector2D(8*D,0),A+FVector2D(-8*D,16)},Hex(TEXT("E8B84A")),4.5f);
            if(T.IsInside(AimMouse))
            {
                const FString Tip=bFeedExpanded?TEXT("Ocultar historial · L"):TEXT("Historial · L");const FSlateFontInfo F=Barlow(32,600);const FVector2D S=Measure(Tip,F);
                const FVector2D P(T.Max.X+16,T.GetCenter().Y-S.Y*.5f-10);
                FSlateDrawElement::MakeBox(E,L+4,G.ToPaintGeometry(S+FVector2D(36,20),FSlateLayoutTransform(P)),&FeedTabBrush,ESlateDrawEffect::None,Fill(FeedTabBrush));
                TextAt(G,E,L+5,Tip,F,P+FVector2D(18,10),Hex(TEXT("F3E6CF")));
            }
        }
        if(!FeedShown())return;
        const FBox2D R=FeedRect();const FVector2D Origin=R.Min,Size=R.GetSize();const float TextW=Size.X-48-24;
        // Pegado al borde: el panel arranca 24 px antes del borde para que no se vea su esquina redondeada izquierda.
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(Size+FVector2D(24,0),FSlateLayoutTransform(Origin-FVector2D(24,0))),&FeedPanelBrush,ESlateDrawEffect::None,Fill(FeedPanelBrush));
        TextAt(G,E,L+1,TEXT("HISTORIAL"),SpacedBarlow(30,700),Origin+FVector2D(24,20),Hex(TEXT("E8B84A")));
        const FSlateFontInfo KindFont=SpacedBarlow(22,700),Body=Barlow(28,500),Foot=Barlow(24,500);
        float Y=72;
        for(int32 I=Duel.Events.Num()-1-FeedOffset;I>=0;--I)
        {
            const auto& Event=Duel.Events[I];const FString Shown=EventLine(I);if(Shown.IsEmpty())continue;const TArray<FString> Lines=WrapWords(Shown,Body,TextW);
            const float Height=30+Lines.Num()*34+16;if(Y+Height>Size.Y-52)break;
            TextAt(G,E,L+1,FString::Printf(TEXT("T%d · %s"),Event.Turn,*Event.Kind),KindFont,Origin+FVector2D(24,Y),Event.Kind==TEXT("DAÑO")?Hex(TEXT("E0563F")):Hex(TEXT("A8916E")));Y+=30;
            for(const auto& Row:Lines){TextAt(G,E,L+1,Row,Body,Origin+FVector2D(24,Y),Hex(TEXT("E8D6B8")));Y+=34;}Y+=16;
        }
        TextAt(G,E,L+1,FeedOffset>0?TEXT("Rueda: recorrer · L: ocultar"):TEXT("Rueda: ver anteriores · L: ocultar"),Foot,Origin+FVector2D(24,Size.Y-42),Hex(TEXT("A8916E")));
    }
    // --- Log de eventos (pedido del usuario): sin fondo; desde el 15/12/2026 a la izquierda, bajo las placas. ---
    // Lee una línea "X juega <carta> → Bot N · ..." del registro: devuelve la carta y los jugadores a los que va dirigida.
    static bool ParseActionEvent(const FString& Raw,FString& Card,TArray<int32>& Targets)
    {
        Card.Reset();Targets.Reset();FString Who,Rest;
        if(!Raw.Split(TEXT(" juega "),&Who,&Rest))return false;
        const int32 Dot=Rest.Find(TEXT(" · "));if(Dot!=INDEX_NONE)Rest.LeftInline(Dot);
        TArray<FString> Parts;Rest.ParseIntoArray(Parts,TEXT(" → "),true);if(Parts.IsEmpty())return false;
        Card=Parts[0].TrimStartAndEnd();
        for(int32 I=1;I<Parts.Num();++I)
        {
            const FString T=Parts[I].TrimStartAndEnd();
            if(T==TEXT("Tú"))Targets.AddUnique(0);
            else if(T.StartsWith(TEXT("Bot ")))Targets.AddUnique(FCString::Atoi(*T.Mid(4)));
        }
        return true;
    }
    // Círculo con la cara de un jugador (gris si está eliminado) y aro latón.
    void DrawPlayerFace(const FGeometry& G,FSlateWindowElementList& E,int32 L,int32 P,FVector2D C,float R) const
    {
        if(!bDuel||!Duel.Valid(P))return;
        const bool Out=!Duel.Alive(P);const int32 Cast=FMath::Clamp(CastOf(P),0,4);
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(R+7,R+7)*2,FSlateLayoutTransform(C-FVector2D(R+7,R+7))),&CircleBrush,ESlateDrawEffect::None,Hex(TEXT("1B0D09"),.92f));
        FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FVector2D(R,R)*2,FSlateLayoutTransform(C-FVector2D(R,R))),&PortraitFor(Cast,Out),ESlateDrawEffect::None,Out?FLinearColor(.8f,.8f,.8f,1):FLinearColor::White);
        SignalCircle(G,E,L+2,C,R+3,Hex(TEXT("E8B84A")),3.f);
    }
    // Objetivos de la carta que está arriba del descarte de acciones (la última jugada), si iba dirigida a alguien.
    TArray<int32> LastPlayedTargets() const
    {
        TArray<int32> Targets;
        if(!bDuel||Deal.Discard.IsEmpty()||Deal.bRestocking)return Targets;
        const FString TopName=FHookActionCardInfo::ForId(Deal.Discard.Last()).Name;
        for(int32 I=Duel.Events.Num()-1;I>=0;--I)
        {
            FString Card;TArray<int32> To;
            if(Duel.Events[I].Kind!=TEXT("ACCIÓN")||!ParseActionEvent(Duel.Events[I].Text,Card,To))continue;
            if(Card==TopName){Targets=To;break;}
        }
        return Targets;
    }
    void DrawLastPlayedTarget(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        const TArray<int32> Targets=LastPlayedTargets();
        const FBox2D Card=FHookTableLayout::Rect(FHookTableLayout::ActionDiscardCenter(),FHookTableLayout::ActionDiscardSize());
        for(int32 I=0;I<Targets.Num()&&I<3;++I)DrawPlayerFace(G,E,L,Targets[I],FVector2D(Card.Max.X-6,Card.Max.Y-40-I*96),44.f);
    }
    // --- Registro a la izquierda (pedido del usuario, 15/12/2026) ---
    // Entre las placas de los rivales y tu retrato, con una pestaña "REGISTRO" para mostrarlo u ocultarlo (tecla L)
    // y "Ver todo", que abre el historial completo en la misma columna. El estado se guarda entre partidas.
    bool bLogHidden=false,bLogPrefsLocked=false; // bloqueado: las escenas QA no escriben la preferencia
    void LoadLogPrefs(){bool Hidden=false;if(GConfig)GConfig->GetBool(TEXT("HookOrCrook.Options"),TEXT("EventLogHidden"),Hidden,GGameUserSettingsIni);bLogHidden=Hidden;}
    void SetLogHidden(bool Hidden,bool bSave=true)
    {
        bLogHidden=Hidden;
        if(bSave&&!bLogPrefsLocked&&GConfig){GConfig->SetBool(TEXT("HookOrCrook.Options"),TEXT("EventLogHidden"),Hidden,GGameUserSettingsIni);GConfig->Flush(false,GGameUserSettingsIni);}
    }
    static FBox2D LogTabRect(){return FBox2D(FVector2D(40,1238),FVector2D(250,1292));}
    static FBox2D LogAllRect(){return FBox2D(FVector2D(262,1238),FVector2D(400,1292));}
    // Se oculta solo en los momentos a pantalla completa y con el explorador de descartes abierto.
    bool LogColumnAllowed() const {return bDuel&&InspectSlot==INDEX_NONE&&!DefenseMomentShown()&&!SpectatorShown()&&!RevealShown()&&!VictoryShown();}
    // La pestaña REGISTRO, "Ver todo" y la tira de eventos se reemplazan por el historial siempre visible.
    bool LogTabsShown() const {return false;}
    bool FeedShown() const {return bDuel&&FeedSlide>.001f&&(LogColumnAllowed()||bVictoryLog);}
    FSlateRoundedBoxBrush FeedPanelBrush{Hex(TEXT("1B0D09"),.96f),FVector4(0,18,18,0),Hex(TEXT("7A5A2E")),3.f};
    FSlateRoundedBoxBrush FeedTabBrush{Hex(TEXT("1B0D09"),.94f),FVector4(0,18,18,0),Hex(TEXT("7A5A2E")),3.f};
    FSlateRoundedBoxBrush FeedTabHoverBrush{Hex(TEXT("2A160E"),.96f),FVector4(0,18,18,0),Hex(TEXT("E8B84A")),3.f};
    bool EventStripShown() const {return LogTabsShown()&&!bLogHidden;}
    static FBox2D EventStripRect(){return FBox2D(FVector2D(60,1306),FVector2D(1180,1516));}
    void ToggleLog(){bFeedExpanded=!bFeedExpanded;FeedOffset=0;bLogHidden=!bFeedExpanded;} // cajón: no se guarda, siempre empieza cerrado
    void OpenFullLog(){bFeedExpanded=true;FeedOffset=0;}
    // Clic en la pestaña, en "Ver todo" o en "Cerrar" del historial completo.
    bool LogClick(FVector2D P)
    {
        if(!LogTabsShown())return false;
        if(LogTabRect().ExpandBy(6).IsInside(P)){ToggleLog();return true;}
        if(LogAllRect().ExpandBy(6).IsInside(P)){OpenFullLog();return true;}
        return false;
    }
    bool OverLogControl(FVector2D P) const
    {return (LogTabsShown()&&(LogTabRect().ExpandBy(6).IsInside(P)||LogAllRect().ExpandBy(6).IsInside(P)));}
    FSlateRoundedBoxBrush LogTabBrush{Hex(TEXT("1B0D09"),.82f),14.f,Hex(TEXT("7A5A2E")),2.f};
    FSlateRoundedBoxBrush LogTabHoverBrush{Hex(TEXT("2A160E"),.92f),14.f,Hex(TEXT("E8B84A")),2.5f};
    void DrawLogTabs(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(!LogTabsShown())return;
        auto Tab=[&](const FBox2D& R,const FString& Label,int32 Chevron)
        {
            const bool Hover=R.ExpandBy(6).IsInside(AimMouse);const FSlateBrush& B=Hover?LogTabHoverBrush:LogTabBrush;
            FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&B,ESlateDrawEffect::None,Fill(B));
            const FSlateFontInfo F=SpacedBarlow(28,700);const FVector2D S=Measure(Label,F);
            const float TextX=R.Min.X+20;const FLinearColor C=Hover?Hex(TEXT("FFF4DE")):Hex(TEXT("E8C98A"));
            TextAt(G,E,L+1,Label,F,FVector2D(TextX,R.GetCenter().Y-S.Y*.5f),C);
            if(Chevron!=0)
            {
                // Flecha de trazo (Barlow no trae los triángulos): hacia abajo si está abierto, a la derecha si está oculto.
                const FVector2D A(R.Max.X-32,R.GetCenter().Y);
                if(Chevron>0)SignalLines(G,E,L+1,{A+FVector2D(-10,-5),A+FVector2D(0,5),A+FVector2D(10,-5)},C,3.5f);
                else SignalLines(G,E,L+1,{A+FVector2D(-5,-10),A+FVector2D(5,0),A+FVector2D(-5,10)},C,3.5f);
            }
        };
        Tab(LogTabRect(),TEXT("REGISTRO"),bLogHidden?-1:1);
        Tab(LogAllRect(),TEXT("Ver todo"),0);
    }
    void DrawEventStrip(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        if(!EventStripShown())return;
        const FBox2D R=EventStripRect();const FSlateFontInfo Body=Barlow(36,600);const float LineH=45,Face=27;
        auto Shadowed=[&](const FString& T,FVector2D P,FLinearColor C)
        {TextAt(G,E,L,T,Body,P+FVector2D(2,3),FLinearColor(0,0,0,.85f*C.A));TextAt(G,E,L+1,T,Body,P,C);};
        // Del más nuevo (abajo) al más viejo (arriba); los viejos se desvanecen.
        float Bottom=R.Max.Y;int32 Shown=0;
        for(int32 I=Duel.Events.Num()-1;I>=0&&Shown<6;--I)
        {
            const auto& Ev=Duel.Events[I];FString Card;TArray<int32> To;
            const bool Action=Ev.Kind==TEXT("ACCIÓN")&&ParseActionEvent(Ev.Text,Card,To);
            // Columna reservada a la derecha para las caras (aro incluido): el texto nunca pasa por debajo.
            const float Slot=(Face+7)*2+8,FacesW=To.IsEmpty()?0.f:To.Num()*Slot+14;
            // Barlow no trae la flecha: se muestra como "»".
            const FString ShownText=EventLine(I);if(ShownText.IsEmpty())continue;
            TArray<FString> Lines=WrapWords(ShownText.Replace(TEXT("→"),TEXT("»")),Body,R.GetSize().X-FacesW);if(Lines.Num()>2)Lines.SetNum(2);
            const float H=Lines.Num()*LineH;if(Bottom-H<R.Min.Y)break;
            const float Alpha=FMath::Clamp(1.f-Shown*.12f,.45f,1.f);
            FLinearColor C=Ev.Kind==TEXT("DAÑO")?Hex(TEXT("FF8A70")):Action?Hex(TEXT("FFCF6A")):Hex(TEXT("F3E6CF"));C.A=Alpha;
            float Y=Bottom-H;
            for(int32 K=0;K<Lines.Num();++K)Shadowed(Lines[K],FVector2D(R.Min.X,Y+K*LineH),C);
            // Si la acción iba dirigida a alguien, su cara en la columna reservada, alineada con el primer renglón.
            for(int32 K=0;K<To.Num();++K)DrawPlayerFace(G,E,L+2,To[K],FVector2D(R.Max.X-FacesW+14+Slot*.5f+K*Slot,Y+LineH*.5f+2),Face);
            Bottom=Y-12;++Shown;
        }
    }
    static bool OverPauseButton(FVector2D P){return MenuButtonRect().IsInside(P);}
    void SetPause(bool Open){bPauseMenu=Open;PauseFocus=0;Hovered=INDEX_NONE;AutoAdvanceWait=0;}
    static constexpr int32 PauseRows=9;
    static float PauseRowTop(int32 I){return 706.f+I*118.f;}
    static constexpr float PauseRowH=98;
    int32 PauseAt(FVector2D P) const
    {
        if(P.X<1420||P.X>2420)return INDEX_NONE;
        for(int32 I=0;I<PauseRows;++I)if(P.Y>=PauseRowTop(I)&&P.Y<=PauseRowTop(I)+PauseRowH)return I;
        return INDEX_NONE;
    }
    void PauseActivate(int32 I)
    {
        if(I>0)Sfx(TEXT("UiClick"),.6f);
        if(I==0)SetPause(false);
        else if(I==1)ToggleManual();
        else if(I==2)SetPaceStep((PaceStep+1)%3);
        else if(I==3)SetDuelCamera((DuelCamera+1)%3);
        else if(I==4)SetEffectsStep((EffectsStep()+1)%(VolumeSteps+1));
        else if(I==5)SetMusicStep((MusicStep()+1)%(VolumeSteps+1));
        else if(I==6)bShowHelp=true;
        else if(I==7){SetPause(false);ExitDuel();}
        else if(I==8)UKismetSystemLibrary::QuitGame(Controller.Get(),Controller.Get(),EQuitPreference::Quit,false);
    }
    void DrawPauseButton(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        DrawTopButtons(G,E,L); // rediseño v1: historial y menú (PlayerAreaUi.inl)
    }
    void DrawPauseMenu(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        // Rediseño v1 (verificación): paleta del saloon y fuentes del rediseño, como las pantallas de la etapa 6.
        // La geometría de los botones no cambia (PauseAt).
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Hex(TEXT("0A0503"),.82f));
        FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FVector2D(1240,1486),FSlateLayoutTransform(FVector2D(1300,410))),&SetupPanelBrush,ESlateDrawEffect::None,Fill(SetupPanelBrush));
        GlowText(G,E,L+2,TEXT("Pausa"),Pirata(140),1920,430,Hex(TEXT("FFF4DE")),Hex(TEXT("4A0D08")),10,Hex(TEXT("FF6A2A")),16,1.f);
        auto Centered=[&](int32 Layer,const FString& T,const FSlateFontInfo& F,float CenterY,FLinearColor C){const FVector2D S=Measure(T,F);TextAt(G,E,Layer,T,F,FVector2D(1920-S.X*.5f,CenterY-S.Y*.5f),C);};
        Centered(L+2,TEXT("La partida espera por ti"),Barlow(42,500),652,Hex(TEXT("D9C3A0")));
        Centered(L+2,TEXT("Asistido: continúa solo cuando no tienes respuestas legales"),Barlow(32,500),1806,Hex(TEXT("A8916E")));
        const FString Labels[]={TEXT("Continuar partida"),bManualControl?TEXT("Control manual · F"):TEXT("Avance asistido · F"),FString::Printf(TEXT("Velocidad · %s"),PaceLabel(PaceStep)),FString::Printf(TEXT("Cámara de duelo · %s"),DuelCameraLabel(DuelCamera)),FString::Printf(TEXT("Volumen de efectos · %s"),*EffectsLabel(EffectsStep())),FString::Printf(TEXT("Volumen de música · %s"),*MusicLabel(MusicStep())),TEXT("Ayuda y controles · F1"),TEXT("Volver al menú principal"),TEXT("Salir del juego")};
        for(int32 I=0;I<PauseRows;++I)
        {
            const bool Focus=PauseFocus==I;const FBox2D R(FVector2D(1420,PauseRowTop(I)),FVector2D(2420,PauseRowTop(I)+PauseRowH));
            if(I==0){DrawPowderButton(G,E,L+2,R,Labels[I],Focus,1.f,70.f);continue;}
            const FSlateBrush& B=Focus?MenuSecondaryHoverBrush:MenuSecondaryBrush;
            FSlateDrawElement::MakeBox(E,L+2,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&B,ESlateDrawEffect::None,Fill(B));
            Centered(L+3,Labels[I],Barlow(50,600),R.GetCenter().Y,Focus?Hex(TEXT("FFF4DE")):Hex(TEXT("E8D6B8")));
        }
    }
