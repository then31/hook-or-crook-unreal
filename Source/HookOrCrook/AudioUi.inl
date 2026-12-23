    // Sonido (22/12/2026). Un observador compara la mesa con el cuadro anterior y lanza el efecto que toca: las reglas
    // no saben nada del sonido. Los WAV salen de Scripts/generate_sounds.py; aquí está la mezcla (volumen de cada uno).
    struct FQueuedSound {FName Name;float Volume,Delay,Pitch;};
    TMap<FName,TStrongObjectPtr<USoundBase>> Sounds;
    TMap<FName,double> SoundPlayedAt;
    TArray<FQueuedSound> SoundQueue;
    // Lo último que se oyó de cada cosa.
    struct FSoundSeen
    {
        int32 MenuScreen=1,MenuFocus=0,PauseFocus=0,Inspect=INDEX_NONE;bool bPause=false,bHelp=false,bLog=false,bOverPrimary=false;
        int32 Turn=INDEX_NONE,Action=0,Discard=0,Rolls=0,Events=0,Stage=0;
        int32 Wounds[6]={},Bits[6]={},Cards[6]={};bool Alive[6]={};
        int32 Hovered=INDEX_NONE,Selected=INDEX_NONE,Marked=0,Choice=INDEX_NONE,Aim=INDEX_NONE;
        double Drum=-100;EHookDuelPhase Phase=EHookDuelPhase::AwaitTurn;
        bool bRevealing=false,bBulletHeard=true,bRolling=false,bDefense=false,bShuffle=false,bEnd=false;
    };
    FSoundSeen Heard;

    // --- Volumen (se guarda en GameUserSettings) ---
    static constexpr int32 VolumeSteps=4;
    static int32 EffectsStep(){return FMath::Clamp(FMath::RoundToInt(FHookAudio::Effects*VolumeSteps),0,VolumeSteps);}
    static FString EffectsLabel(int32 Step){return Step==0?FString(TEXT("Sin sonido")):FString::Printf(TEXT("%d %%"),Step*100/VolumeSteps);}
    void SetEffectsStep(int32 Step,bool bSave=true)
    {
        FHookAudio::Effects=FMath::Clamp(Step,0,VolumeSteps)/float(VolumeSteps);
        if(bSave&&GConfig){GConfig->SetFloat(TEXT("HookOrCrook.Options"),TEXT("EffectsVolume"),FHookAudio::Effects,GGameUserSettingsIni);GConfig->Flush(false,GGameUserSettingsIni);}
    }
    void LoadSounds()
    {
        float V=FHookAudio::Effects;
        if(GConfig&&GConfig->GetFloat(TEXT("HookOrCrook.Options"),TEXT("EffectsVolume"),V,GGameUserSettingsIni))FHookAudio::Effects=FMath::Clamp(V,0.f,1.f);
        LoadMusic();
        for(const TCHAR* Name:{TEXT("DrumSpin"),TEXT("DrumReload"),TEXT("RevealRise"),TEXT("RevealLand"),TEXT("CardDrop"),TEXT("CardLand"),
            TEXT("Bullet00"),TEXT("Bullet01"),TEXT("Bullet03"),TEXT("Bullet04"),TEXT("Bullet05"),TEXT("Bullet06"),TEXT("Bullet07"),TEXT("Bullet08"),TEXT("Bullet09"),
            TEXT("Wound"),TEXT("Heal"),TEXT("Freeze"),TEXT("Poison"),TEXT("Shield"),TEXT("Token"),TEXT("Eliminated"),TEXT("Victory"),TEXT("Defeat"),
            TEXT("TurnMine"),TEXT("TurnOther"),TEXT("DefenseAlert"),TEXT("AimLock"),TEXT("CardHover"),TEXT("CardSelect"),TEXT("CardPlay"),TEXT("CardDraw"),TEXT("CardDiscard"),
            TEXT("Shuffle"),TEXT("Outlawed"),TEXT("DieRoll"),TEXT("DieHit"),TEXT("DieMiss"),TEXT("UiHover"),TEXT("UiClick"),TEXT("UiBack")})
        {
            USoundBase* S=LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/HookOrCrook/Audio/S_%s.S_%s"),Name,Name));
            if(S)Sounds.Emplace(FName(Name),S);else UE_LOG(LogTemp,Warning,TEXT("HOC_SOUND missing %s"),Name);
        }
    }

    // --- Cola ---
    void Sfx(const TCHAR* Name,float Volume=1.f,float Delay=0.f,float Pitch=1.f){SoundQueue.Add({FName(Name),Volume,Delay,Pitch});}
    // Cartas y clics: una variación mínima de tono para que no suenen a máquina.
    void SfxVaried(const TCHAR* Name,float Volume=1.f,float Delay=0.f){Sfx(Name,Volume,Delay,FMath::FRandRange(.95f,1.06f));}
    void FlushSounds(float Delta)
    {
        for(int32 I=0;I<SoundQueue.Num();)
        {
            SoundQueue[I].Delay-=Delta;if(SoundQueue[I].Delay>0){++I;continue;}
            const FQueuedSound Q=SoundQueue[I];SoundQueue.RemoveAt(I);
            // El mismo efecto pedido dos veces casi a la vez se oye una sola.
            double& Last=SoundPlayedAt.FindOrAdd(Q.Name,-100.0);if(AnimationTime-Last<.035)continue;
            Last=AnimationTime;
            const TStrongObjectPtr<USoundBase>* S=Sounds.Find(Q.Name);
            UE_LOG(LogTemp,Verbose,TEXT("HOC_SOUND %s"),*Q.Name.ToString());
#if WITH_DEV_AUTOMATION_TESTS
            if(bSoundTrace)UE_LOG(LogTemp,Display,TEXT("HOC_SOUND %s t=%.2f found=%d"),*Q.Name.ToString(),AnimationTime,S!=nullptr);
#endif
            if(S&&Controller.IsValid()&&FHookAudio::Effects>0)UGameplayStatics::PlaySound2D(Controller->GetWorld(),S->Get(),Q.Volume*FHookAudio::Effects,Q.Pitch,0.f,nullptr,nullptr,true);
        }
    }
#if WITH_DEV_AUTOMATION_TESTS
    bool bSoundTrace=FParse::Param(FCommandLine::Get(),TEXT("HookSoundTrace"));
#endif

    // --- Observador ---
    int32 SoundBits(int32 P) const {return (Duel.Poison[P]?1:0)|(Duel.Frozen[P]?2:0)|(Duel.NoTarget[P]?4:0)|(Duel.Shield[P]?8:0);}
    // Da por oído todo lo que hay en la mesa.
    void HearNothing()
    {
        Heard.Drum=DrumSpinStart;Heard.Events=Duel.EventSerial;Heard.Discard=SettledDiscard().Num();Heard.Phase=Duel.Phase;Heard.Action=Duel.Serial;Heard.Turn=Duel.Turn;
        for(int32 P=0;P<Duel.PlayerCount;++P){Heard.Wounds[P]=Duel.Wounds[P];Heard.Bits[P]=SoundBits(P);Heard.Cards[P]=Duel.Hands[P].Num();Heard.Alive[P]=Duel.Alive(P);}
    }
    // Partida nueva: se reparte la mano y nada de lo anterior cuenta como cambio.
    void ResetSounds()
    {
        const FSoundSeen Before=Heard;Heard=FSoundSeen();SoundQueue.Reset();
        Heard.MenuScreen=MenuScreen;Heard.MenuFocus=Before.MenuFocus;Heard.Drum=DrumSpinStart;Heard.Events=Duel.EventSerial;Heard.Discard=SettledDiscard().Num();Heard.Phase=Duel.Phase;Heard.Action=Duel.Serial;
        HearNothing();
        for(int32 I=0;I<5;++I)SfxVaried(TEXT("CardDraw"),.5f,.05f+I*.075f);
        Heard.Turn=Duel.Turn;Sfx(Duel.Active==LocalPlayer?TEXT("TurnMine"):TEXT("TurnOther"),.55f,.65f);
    }
    void TickSound(float Delta)
    {
        TickMusic(Delta);
        ObserveScreenSounds();
        if(bDuel&&MenuScreen==0)ObserveTableSounds();
        FlushSounds(Delta);
    }
    void ObserveScreenSounds()
    {
        if(MenuScreen!=0&&MenuScreen==Heard.MenuScreen&&!bShowHelp&&MenuFocus>=0&&MenuFocus!=Heard.MenuFocus)Sfx(TEXT("UiHover"),.4f);
        if(bPauseMenu&&Heard.bPause&&PauseFocus>=0&&PauseFocus!=Heard.PauseFocus)Sfx(TEXT("UiHover"),.4f);
        auto Panel=[&](bool Now,bool Was){if(Now!=Was)Sfx(Now?TEXT("UiClick"):TEXT("UiBack"),.5f);};
        Panel(bPauseMenu,Heard.bPause);Panel(bShowHelp,Heard.bHelp);
        if(bDuel){Panel(bFeedExpanded,Heard.bLog);Panel(InspectSlot!=INDEX_NONE,Heard.Inspect!=INDEX_NONE);}
        const bool Primary=bDuel&&MenuScreen==0&&!bPauseMenu&&!bShowHelp&&!Busy()&&CanUseDuelPrimary()&&OverPrimary(AimMouse);
        if(Primary&&!Heard.bOverPrimary)Sfx(TEXT("UiHover"),.35f);
        Heard.MenuScreen=MenuScreen;Heard.MenuFocus=MenuFocus;Heard.PauseFocus=PauseFocus;Heard.Inspect=InspectSlot;
        Heard.bPause=bPauseMenu;Heard.bHelp=bShowHelp;Heard.bLog=bFeedExpanded;Heard.bOverPrimary=Primary;
    }
    void HearBullet(int32 Type,float Volume)
    {
        Heard.bBulletHeard=true;
        if(Type>=0&&Type<10&&Type!=2)Sfx(*FString::Printf(TEXT("Bullet%02d"),Type),Volume); // @#$%! trae su explosión (HookIllustratedBulletFX)
    }
    void ObserveReveal()
    {
        // El tambor: una recámara al revelar, vuelta entera al recargar.
        if(DrumSpinStart!=Heard.Drum){Heard.Drum=DrumSpinStart;Sfx(DrumSpinTime>.5f?TEXT("DrumReload"):TEXT("DrumSpin"),.8f);}
        const bool Revealing=Controller->IsBulletRevealing();
        if(Revealing&&!Heard.bRevealing){Heard.bBulletHeard=false;Sfx(TEXT("RevealRise"),.6f,0,.7f/RevealRise());}
        // Escena de revelación: 1 sube, 2 se lee, 3 baja a la pila.
        const int32 Stage=!bRevealActive?0:RevealAge>=RevealHoldEnd?3:RevealAge>=RevealRise()?2:1;
        if(Stage!=Heard.Stage)
        {
            if(Stage==2){Sfx(TEXT("RevealLand"),.65f);HearBullet(RevealType,.9f);}
            if(Stage==3){if(!Heard.bBulletHeard)HearBullet(RevealType,.7f);Sfx(TEXT("CardDrop"),.45f);}
            if(Stage==0&&Heard.Stage==3)SfxVaried(TEXT("CardLand"),.7f);
            Heard.Stage=Stage;
        }
        // Sin escena (cámara "Solo cuando me afecta"): la bala suena al quedar boca arriba en la mesa.
        if(!Revealing&&Heard.bRevealing&&!RevealHolding()&&!Heard.bBulletHeard){SfxVaried(TEXT("CardLand"),.7f);HearBullet(Controller->CurrentBulletType(),.65f);}
        Heard.bRevealing=Revealing;
    }
    void ObserveDie()
    {
        // Trick Shot encadena tiradas sin un cuadro de pausa: que la cola de caras baje también es una tirada nueva.
        const bool Rolling=Controller->IsDieRolling();const int32 Rolls=Duel.RollFaces.Num();
        const bool Next=Rolling&&Heard.bRolling&&Rolls<Heard.Rolls;
        if(Heard.bRolling&&(!Rolling||Next))Sfx(Controller->DieSucceeded()?TEXT("DieHit"):TEXT("DieMiss"),.7f);
        if(Rolling&&(!Heard.bRolling||Next))SfxVaried(TEXT("DieRoll"),.7f);
        Heard.bRolling=Rolling;Heard.Rolls=Rolls;
    }
    void ObservePlayers()
    {
        bool Hurt=false,Healed=false,Out=false,HurtMe=false;int32 Gained=0;
        for(int32 P=0;P<Duel.PlayerCount;++P)
        {
            const int32 Delta=Duel.Wounds[P]-Heard.Wounds[P],Bits=SoundBits(P),New=Bits&~Heard.Bits[P],Cards=Duel.Hands[P].Num();const bool Alive=Duel.Alive(P);
            if(Delta>0){Hurt=true;HurtMe|=P==LocalPlayer;}if(Delta<0)Healed=true;if(Heard.Alive[P]&&!Alive)Out=true;
            if(Alive){if(New&1)Sfx(TEXT("Poison"),.55f,.1f);if(New&2)Sfx(TEXT("Freeze"),.6f,.1f);if(New&4)Sfx(TEXT("Token"),.5f,.25f);if(New&8)Sfx(TEXT("Shield"),.6f);}
            if(Cards>Heard.Cards[P])
            {
                if(P==LocalPlayer)for(int32 I=0;I<FMath::Min(5,Cards-Heard.Cards[P]);++I)SfxVaried(TEXT("CardDraw"),.55f,I*.08f);
                else SfxVaried(TEXT("CardDraw"),.25f,.05f*++Gained);
            }
            Heard.Wounds[P]=Duel.Wounds[P];Heard.Bits[P]=Bits;Heard.Cards[P]=Cards;Heard.Alive[P]=Alive;
        }
        if(Hurt)Sfx(TEXT("Wound"),HurtMe?1.f:.7f);
        if(Healed)Sfx(TEXT("Heal"),.6f);
        if(Out)Sfx(TEXT("Eliminated"),.85f,.2f);
    }
    void ObserveTableSounds()
    {
        ObserveReveal();ObserveDie();ObservePlayers();
        if(Duel.Serial!=Heard.Action)
        {Heard.Action=Duel.Serial;if(!Duel.Stack.IsEmpty()&&Duel.Stack.Last().Serial==Duel.Serial){if(Duel.Stack.Last().Card/4==4)Sfx(TEXT("Outlawed"),.8f);else SfxVaried(TEXT("CardPlay"),.8f);}}
        // Suena cuando llega a la pila, no cuando el motor la descarta (ChainUi.inl).
        const int32 Settled=SettledDiscard().Num();if(Settled>Heard.Discard)SfxVaried(TEXT("CardDiscard"),.4f,.12f);
        Heard.Discard=Settled;
        const bool Shuffling=bDuelRecycling&&bDuelShuffleStarted;if(Shuffling&&!Heard.bShuffle)Sfx(TEXT("Shuffle"),.7f);Heard.bShuffle=Shuffling;
        if(Duel.Turn!=Heard.Turn){Heard.Turn=Duel.Turn;if(Duel.Phase!=EHookDuelPhase::Finished)Sfx(Duel.Active==LocalPlayer?TEXT("TurnMine"):TEXT("TurnOther"),.55f,.1f);}
        if(Duel.Phase!=Heard.Phase){if(Heard.Phase==EHookDuelPhase::ChooseTarget&&Duel.Phase==EHookDuelPhase::Attack)Sfx(TEXT("AimLock"),.6f);Heard.Phase=Duel.Phase;}
        const bool Defense=DefenseMomentWanted()&&Duel.Phase==EHookDuelPhase::Defense&&IsLocalDecision();if(Defense&&!Heard.bDefense)Sfx(TEXT("DefenseAlert"),.75f);Heard.bDefense=Defense;
        const bool End=VictoryWanted();if(End&&!Heard.bEnd)Sfx(Duel.Winner==LocalPlayer?TEXT("Victory"):TEXT("Defeat"),.85f,.7f);Heard.bEnd=End;
        // Lo que eliges con el ratón. Si el estado acaba de cambiar, la selección la puso el juego y no suena.
        if(Duel.EventSerial==Heard.Events)
        {
            if(Hovered!=Heard.Hovered&&Hovered!=INDEX_NONE)SfxVaried(TEXT("CardHover"),.18f);
            if((State.SelectedCard!=Heard.Selected&&State.SelectedCard!=INDEX_NONE)||HandSelection.Num()>Heard.Marked)SfxVaried(TEXT("CardSelect"),.5f);
            if((ChoiceSelected!=Heard.Choice&&ChoiceSelected!=INDEX_NONE)||(AimSelected!=Heard.Aim&&AimSelected!=INDEX_NONE))Sfx(TEXT("UiHover"),.6f);
        }
#if WITH_DEV_AUTOMATION_TESTS
        if(bSoundTrace)for(int32 I=FMath::Max(0,Duel.Events.Num()-(Duel.EventSerial-Heard.Events));I<Duel.Events.Num();++I)UE_LOG(LogTemp,Display,TEXT("HOC_EVENT %s | %s"),*Duel.Events[I].Kind,*Duel.Events[I].Text);
#endif
        Heard.Events=Duel.EventSerial;Heard.Hovered=Hovered;Heard.Selected=State.SelectedCard;Heard.Marked=HandSelection.Num();Heard.Choice=ChoiceSelected;Heard.Aim=AimSelected;
    }
