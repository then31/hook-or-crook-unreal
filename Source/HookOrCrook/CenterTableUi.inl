    // Rediseño v1, etapa 3: centro de la mesa. El tambor de revólver es el mazo de balas:
    // tres planos 3D sobre el paño (sombra y brillo fijos, tambor que gira) y etiquetas en Slate.
    // Posiciones compartidas con el controlador en TableLayout.h.
    TArray<TWeakObjectPtr<AStaticMeshActor>> DrumActors;      // 0 sombra, 1 tambor, 2 brillo
    TArray<TStrongObjectPtr<UTexture2D>> DrumTextures;
    int32 DrumSeenBullets=INDEX_NONE;
    bool bDrumWasRestocking=false;
    float DrumFrom=0,DrumTo=0,DrumSpinTime=.35f;
    double DrumSpinStart=-100;
    void LoadDrumAssets()
    {
        for(const TCHAR* Name:{TEXT("T_Drum_Shadow"),TEXT("T_Drum"),TEXT("T_Drum_Shine")})
            DrumTextures.Emplace(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/HookOrCrook/Textures/Redesign/Table/%s.%s"),Name,Name)));
    }
    float DrumAngle() const
    {
        const float T=FMath::Clamp(float(AnimationTime-DrumSpinStart)/DrumSpinTime,0.f,1.f);
        return DrumFrom+(DrumTo-DrumFrom)*(1.f-FMath::Pow(1.f-T,3.f));
    }
    void SpinDrum(float Degrees,float Seconds)
    {const float Now=DrumAngle();DrumFrom=Now;DrumTo=Now+Degrees;DrumSpinTime=Seconds;DrumSpinStart=AnimationTime;}
    void HideDrum(){for(auto& A:DrumActors)if(A.IsValid())A->SetActorHiddenInGame(true);}
    void SyncDrum()
    {
        if(!Controller.IsValid()||!RivalMaterial.IsValid()||!RivalPlane.IsValid()||DrumTextures.Num()!=3)return;
        if(MenuScreen!=0){HideDrum();return;}
        // Revelar una bala gira el tambor una recámara (60° en 0,35 s); la recarga, una vuelta completa.
        const int32 Remaining=Controller->RemainingBullets();
        if(DrumSeenBullets!=INDEX_NONE&&Remaining<DrumSeenBullets)SpinDrum(60.f*(DrumSeenBullets-Remaining),.35f);
        DrumSeenBullets=Remaining;
        const bool Restocking=Controller->IsBulletRestocking();
        if(Restocking&&!bDrumWasRestocking)SpinDrum(360.f,.9f);
        bDrumWasRestocking=Restocking;
        UWorld* World=Controller->GetWorld();if(!World)return;
        while(DrumActors.Num()<3)DrumActors.Add(nullptr);
        for(int32 I=0;I<3;++I)
        {
            if(!DrumActors[I].IsValid())
            {
                FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                AStaticMeshActor* Actor=World->SpawnActor<AStaticMeshActor>(FVector::ZeroVector,FRotator(0,90,0),Params);
                if(!Actor)continue;
                UStaticMeshComponent* Mesh=Actor->GetStaticMeshComponent();
                Mesh->SetMobility(EComponentMobility::Movable);Mesh->SetStaticMesh(RivalPlane.Get());
                Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetCastShadow(false);
                // Por encima de SaloonTable (prioridad 10): sombra, tambor y brillo.
                Mesh->SetTranslucentSortPriority(11+I);
                UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(RivalMaterial.Get(),Actor);
                Mid->SetTextureParameterValue(TEXT("Figure"),DrumTextures[I].Get());
                Mid->SetTextureParameterValue(TEXT("Glow"),DrumTextures[I].Get());
                Mid->SetScalarParameterValue(TEXT("GlowStrength"),0.f);
                Mesh->SetMaterial(0,Mid);
                // El lienzo de las capas cubre 576 unidades (Scripts/generate_drum.py).
                Actor->SetActorScale3D(FVector(5.76f,5.76f,1));
                DrumActors[I]=Actor;
            }
            AStaticMeshActor* Actor=DrumActors[I].Get();if(!Actor)continue;
            Actor->SetActorLocationAndRotation(FHookTableLayout::World(FHookTableLayout::DrumCenter(),13.f+I),FRotator(0,90.f+(I==1?DrumAngle():0.f),0));
            Actor->SetActorHiddenInGame(false);
        }
    }
    static bool OverDrum(FVector2D P){return FVector2D::DistSquared(P,FHookTableLayout::DrumCenter())<=FMath::Square(FHookTableLayout::DrumRadius);}
    // Número del tambor, rótulos y "Última: <bala>".
    void DrawTableCenter(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        const FVector2D Drum=FHookTableLayout::DrumCenter();const float Lit=1.f-.72f*DuelEase(); // en el duelo se apagan con la mesa
        const bool Restock=Controller->CanRestockBullets();
        const FString Count=FString::FromInt(Controller->RemainingBullets());
        const FSlateFontInfo Number=Pirata(91);const FVector2D NumberSize=Measure(Count,Number);
        TextAt(G,E,L,Count,Number,Drum-NumberSize*.5f,Hex(TEXT("2A1608"),Lit));
        const FString Label=Restock?TEXT("RECARGAR EL TAMBOR"):TEXT("MAZO DE BALAS");
        FLinearColor LabelColor=Restock?Hex(TEXT("FFCF6A")):Hex(TEXT("E8C98A"));
        if(Restock)LabelColor.A=.65f+.35f*FMath::Sin(float(AnimationTime)*4.f);
        LabelColor.A*=Lit;
        const FSlateFontInfo LabelFont=SpacedBarlow(36,700);const FVector2D LabelSize=Measure(Label,LabelFont);
        TextAt(G,E,L,Label,LabelFont,FVector2D(Drum.X-LabelSize.X*.5f,1574),LabelColor);
        if(bBulletHovered&&!Restock&&!Controller->IsBulletRevealing())
            SignalCircle(G,E,L,Drum,FHookTableLayout::DrumRadius+14,Hex(TEXT("FFCF6A"),.7f),3);
        const TArray<int32>& Discard=Controller->GetBulletDiscard();
        if(!Discard.IsEmpty()&&!BulletInPlay()&&!Controller->IsBulletRevealing()&&!Controller->IsBulletRestocking())
        {
            const FString Last=FString::Printf(TEXT("Última: %s"),FHookBulletCardInfo::ForType(FHookBulletDeckState::TypeOf(Discard.Last())).Name);
            const FSlateFontInfo Font=Barlow(36,600);const FVector2D Size=Measure(Last,Font);
            TextAt(G,E,L,Last,Font,FVector2D(FHookTableLayout::BulletDiscardCenter().X-Size.X*.5f,1574),Hex(TEXT("D9C3A0"),Lit));
        }
    }
