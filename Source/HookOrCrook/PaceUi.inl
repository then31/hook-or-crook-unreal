    // Ritmo de la partida (22/12/2026): velocidad elegida y atajos para quien ya ha caído. Las esperas están en UiAdvancePolicy.
    int32 PaceStep=0; // 0 normal, 1 rápida, 2 muy rápida (se guarda)
    static const TCHAR* PaceLabel(int32 V){static const TCHAR* Labels[]={TEXT("Normal"),TEXT("Rápida"),TEXT("Muy rápida")};return Labels[FMath::Clamp(V,0,2)];}
    static const TCHAR* PaceNote(int32 V)
    {
        static const TCHAR* Notes[]={TEXT("Tiempo de sobra para leer cada carta."),TEXT("Las pausas de los rivales duran un tercio menos."),TEXT("Pausas mínimas: para cuando ya conoces las cartas.")};
        return Notes[FMath::Clamp(V,0,2)];
    }
    float TableSpeed() const {static constexpr float Speeds[]={1.f,1.5f,2.4f};return Speeds[FMath::Clamp(PaceStep,0,2)];}
    float TablePace() const {return bAutoPlay?AutoPlaySpeed:TableSpeed();}
    void SetPaceStep(int32 V,bool bSave=true)
    {
        PaceStep=FMath::Clamp(V,0,2);
        if(bSave&&GConfig){GConfig->SetInt(TEXT("HookOrCrook.Options"),TEXT("TablePace"),PaceStep,GGameUserSettingsIni);GConfig->Flush(false,GGameUserSettingsIni);}
    }
    void LoadPace(){int32 V=0;if(GConfig&&GConfig->GetInt(TEXT("HookOrCrook.Options"),TEXT("TablePace"),V,GGameUserSettingsIni))PaceStep=FMath::Clamp(V,0,2);}

    // --- Te eliminaron: seguir mirando, saltar al final o empezar otra ---
    bool bEndRequested=false;
    bool OutShown() const
    {return bDuel&&MenuScreen==0&&!bAutoPlay&&!Duel.Alive(LocalPlayer)&&Duel.Phase!=EHookDuelPhase::Finished&&!BlastHolding()&&!RevealShown()&&InspectSlot==INDEX_NONE;}
    static FBox2D OutRect(int32 Id){const float X=1370+Id*560;return FBox2D(FVector2D(X,1960),FVector2D(X+540,2080));}
    int32 OutHit(FVector2D P) const {if(OutShown())for(int32 Id=0;Id<2;++Id)if(OutRect(Id).IsInside(P))return Id;return INDEX_NONE;}
    void OutClick(int32 Id)
    {
        Sfx(TEXT("UiClick"),.6f);
        if(Id==0)bEndRequested=true;else StartDuel();
    }
    // Juega el resto de una vez con las mismas decisiones de los bots (como SimulationMatchRunner) y deja la mesa en el final.
    bool PlayToEnd()
    {
        if(Duel.Alive(LocalPlayer)||Duel.Phase==EHookDuelPhase::Finished){bEndRequested=false;return false;}
        if(bDuelPendingShot||bDuelRecycling||Duel.Phase==EHookDuelPhase::Revealing||Controller->IsBulletRevealing()||Controller->IsBulletRestocking()||Controller->IsDieRolling())return false;
        bEndRequested=false;
        auto& Bullets=Controller->GetBulletRulesState();
        for(int32 Step=0;Step<20000&&Duel.Phase!=EHookDuelPhase::Finished;++Step)
        {
            const int32 Actor=Duel.DecisionPlayer(),Card=Duel.BotCard(Actor);bool Moved=false;
            if(Card!=INDEX_NONE)Moved=Duel.Play(Actor,Card);
            else if(Duel.Phase==EHookDuelPhase::ChooseTarget||Duel.Phase==EHookDuelPhase::BiteTarget)Moved=Duel.ChooseTarget(Actor,Duel.BotTarget(Actor));
            else if(Duel.Phase==EHookDuelPhase::Attack||Duel.Phase==EHookDuelPhase::ExtraShot)Moved=Duel.BeginShot(Actor);
            else if(Duel.Phase==EHookDuelPhase::Revealing)
            {
                if(Bullets.DrawPile.IsEmpty()){Bullets.BeginRestock();Bullets.FinishRestock();}
                if(Bullets.Reveal()){Bullets.Finish();Moved=Duel.BulletReady(FHookBulletDeckState::TypeOf(Bullets.Current));}
            }
            else if(Duel.Phase==EHookDuelPhase::Defense)Moved=Duel.Resolve(Actor);
            else Moved=Duel.Continue(Actor);
            Duel.RollFaces.Reset();Duel.PublicDiscards.Reset();
            TickFalls(); // anota quién cae y por qué, para la pantalla final
            if(!Moved)break;
        }
        // Nada de lo saltado se anima ni suena: solo el final.
        BlastSeen=Duel.Blasts;DuelSeenRecycle=Duel.Recycles;ResetStackView();EndReveal();DropChain();ResetDuelRow();
        Controller->ReconcileActionDiscard(Duel.Discard);Controller->RefreshBulletRulesPresentation();
        SyncDuel();HearNothing();
        return true;
    }
    void DrawOutPanel(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        const FString Title=CastInfo(FMath::Clamp(LocalCast,0,4)).bFeminine?TEXT("Has quedado eliminada"):TEXT("Has quedado eliminado");
        const FSlateFontInfo F=Pirata(76);const FVector2D S=Measure(Title,F);
        MomentBox(G,E,L,FBox2D(FVector2D(1330,1810),FVector2D(2510,2120)),MomentPanelBrush,1.f);
        TextAt(G,E,L+1,Title,F,FVector2D(1920-S.X*.5f,1840),Hex(TEXT("FFF4DE")));
        const TCHAR* Labels[]={bEndRequested?TEXT("Terminando…"):TEXT("Ir al final"),TEXT("Otra partida")};
        for(int32 Id=0;Id<2;++Id)
        {
            const FBox2D R=OutRect(Id);const bool Hover=R.IsInside(AimMouse);const FSlateBrush& B=Hover?MenuSecondaryHoverBrush:MenuSecondaryBrush;
            FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(R.GetSize(),FSlateLayoutTransform(R.Min)),&B,ESlateDrawEffect::None,Fill(B));
            const FSlateFontInfo LF=Barlow(50,700);const FVector2D LS=Measure(Labels[Id],LF);
            TextAt(G,E,L+2,Labels[Id],LF,R.GetCenter()-LS*.5f,Hover?Hex(TEXT("FFF4DE")):Hex(TEXT("E8D6B8")));
        }
    }
