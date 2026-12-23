    // Música (22/12/2026): una pista para el menú y otra para la partida, con fundido entre ellas. Se aparta cuando algo
    // tiene que oírse (la bala que se revela, @#$%!, la pausa, el final). Las pistas salen de Scripts/generate_music.py.
    enum EMusicTrack{MusicMenu,MusicMatch,MusicTracks};
    TStrongObjectPtr<USoundWave> MusicWaves[MusicTracks];
    TStrongObjectPtr<UAudioComponent> MusicPlayers[MusicTracks];
    float MusicFade[MusicTracks]={},MusicDuck=1;
    static constexpr float MusicFadeIn=1.8f,MusicFadeOut=1.4f;

    static int32 MusicStep(){return FMath::Clamp(FMath::RoundToInt(FHookAudio::Music*VolumeSteps),0,VolumeSteps);}
    static FString MusicLabel(int32 Step){return Step==0?FString(TEXT("Sin música")):EffectsLabel(Step);}
    void SetMusicStep(int32 Step,bool bSave=true)
    {
        FHookAudio::Music=FMath::Clamp(Step,0,VolumeSteps)/float(VolumeSteps);
        if(bSave&&GConfig){GConfig->SetFloat(TEXT("HookOrCrook.Options"),TEXT("MusicVolume"),FHookAudio::Music,GGameUserSettingsIni);GConfig->Flush(false,GGameUserSettingsIni);}
    }
    void LoadMusic()
    {
        float V=FHookAudio::Music;
        if(GConfig&&GConfig->GetFloat(TEXT("HookOrCrook.Options"),TEXT("MusicVolume"),V,GGameUserSettingsIni))FHookAudio::Music=FMath::Clamp(V,0.f,1.f);
        const TCHAR* Names[]={TEXT("M_Menu"),TEXT("M_Match")};
        for(int32 I=0;I<MusicTracks;++I)
        {
            USoundWave* W=LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/HookOrCrook/Audio/%s.%s"),Names[I],Names[I]));
            if(!W){UE_LOG(LogTemp,Warning,TEXT("HOC_MUSIC missing %s"),Names[I]);continue;}
            // Con el volumen a cero sigue contando el tiempo: al subirlo la canción continúa, no se corta.
            W->bLooping=true;W->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;MusicWaves[I].Reset(W);
        }
    }
    int32 MusicWanted() const {return bDuel&&MenuScreen==0?MusicMatch:MusicMenu;}
    // Cuánto se aparta la música: 1 suena entera.
    float MusicDuckWanted() const
    {
        if(BlastHolding())return .2f;
        if(bPauseMenu||bShowHelp)return MusicWanted()==MusicMatch?.4f:1.f;
        if(MusicWanted()!=MusicMatch)return 1.f;
        if(Duel.Phase==EHookDuelPhase::Finished)return .3f;
        return bRevealActive?.45f:1.f;
    }
    void TickMusic(float Delta)
    {
        const int32 Want=MusicWanted();const float Aim=MusicDuckWanted();
        MusicDuck=FMath::FInterpTo(MusicDuck,Aim,Delta,Aim<MusicDuck?9.f:1.6f); // se aparta rápido y vuelve despacio
        for(int32 I=0;I<MusicTracks;++I)
        {
            MusicFade[I]=FMath::Clamp(MusicFade[I]+(I==Want?Delta/MusicFadeIn:-Delta/MusicFadeOut),0.f,1.f);
            UAudioComponent* Player=MusicPlayers[I].Get();
            if(MusicFade[I]<=0){if(Player){Player->Stop();MusicPlayers[I].Reset();}continue;}
            // Curva de igual potencia: en el cruce no hay un bajón.
            const float Gain=FMath::Sin(MusicFade[I]*HALF_PI)*MusicDuck*FHookAudio::Music;
            if(Player){Player->SetVolumeMultiplier(Gain);continue;}
            if(!MusicWaves[I].IsValid()||!Controller.IsValid())continue;
            Player=UGameplayStatics::CreateSound2D(Controller->GetWorld(),MusicWaves[I].Get(),Gain,1.f,0.f,nullptr,false,false);
            if(!Player)continue;
            Player->bIsUISound=true;MusicPlayers[I].Reset(Player);Player->Play();
#if WITH_DEV_AUTOMATION_TESTS
            if(bSoundTrace)UE_LOG(LogTemp,Display,TEXT("HOC_MUSIC start=%d t=%.2f"),I,AnimationTime);
#endif
        }
    }
    bool MusicPlaying(int32 Track) const {return MusicPlayers[Track].IsValid()&&MusicPlayers[Track]->IsPlaying();}
