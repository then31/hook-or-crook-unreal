    // Las cartas en juego no se van al descarte hasta que termina su cadena (pedido del usuario, 22/12/2026). El motor las
    // descarta al resolverse, como siempre; aquí solo se retrasa lo que se ve. Al acabar se juntan en abanico y saltan una
    // tras otra a la pila; en el duelo la bala hace lo mismo hacia la suya.
    struct FChainFlight
    {
        int32 Card=INDEX_NONE,Index=0,Count=1;bool bBullet=false,bCut=false,bLanded=false;
        FVector2D From=FVector2D::ZeroVector,Fan=FVector2D::ZeroVector;float FromW=0,FromAngle=0;double Born=0;
    };
    TArray<FChainFlight> ChainFlights;
    TArray<int32> HeldDiscards,ChainCards; // retenidas (ya en el descarte del motor) y cartas vistas en la cadena
    bool bChainBullet=false,bDuelOpen=false;
    static constexpr float ChainGather=.28f,ChainStagger=.08f,ChainJump=.44f;

    // Quieto un momento al terminar, para poder leer cómo quedó la cadena.
    float ChainHold() const {return .6f/TableSpeed();}
    float ChainAge(const FChainFlight& F) const {return float(AnimationTime-F.Born)*TableSpeed();}
    static float ChainLandAt(const FChainFlight& F){return ChainGather+F.Index*ChainStagger+ChainJump;}
    bool ChainOpen() const
    {
        if(!bDuel||Duel.Phase==EHookDuelPhase::Finished)return false;
        if(!Duel.Stack.IsEmpty()||Duel.ResolvingCard!=INDEX_NONE)return true;
        if(Duel.Phase==EHookDuelPhase::Revealing)return false;
        return bDuelOpen||RevealCovering()||AnimationTime-StackDoneAt<ChainHold();
    }
    // El rival no dispara hasta que las cartas han llegado: la escena de la bala taparía el vuelo.
    bool ChainBlocksShot() const
    {
        if(Duel.Phase!=EHookDuelPhase::Attack&&Duel.Phase!=EHookDuelPhase::ExtraShot)return false;
        return !HeldDiscards.IsEmpty()||ChainFlights.ContainsByPredicate([](const FChainFlight& F){return !F.bLanded;});
    }
    // La bala del duelo sigue en juego: su carta 3D no aparece en la pila hasta que aterriza.
    bool BulletInPlay() const {return bDuel&&(bChainBullet||ChainFlights.ContainsByPredicate([](const FChainFlight& F){return F.bBullet&&!F.bLanded;}));}
    // Lo que la pila de descarte enseña: todo menos lo que sigue en juego o volando.
    TArray<int32> SettledDiscard() const
    {
        TArray<int32> Out=Duel.Discard;
        Out.RemoveAll([&](int32 Id){return HeldDiscards.Contains(Id)||ChainFlights.ContainsByPredicate([&](const FChainFlight& F){return !F.bBullet&&!F.bLanded&&F.Card==Id;});});
        return Out;
    }
    void DropChain(){ChainFlights.Reset();HeldDiscards.Reset();ChainCards.Reset();bChainBullet=bDuelOpen=false;}
    // Deja en la pila, sin animar, lo que estuviera retenido o en el aire (se baraja el descarte o acaba la partida).
    void SettleChain()
    {
        TArray<int32> Ids;for(const auto& F:ChainFlights)if(!F.bBullet&&!F.bLanded)Ids.Add(F.Card);
        Ids.Append(HeldDiscards);ChainFlights.Reset();HeldDiscards.Reset();ChainCards.Reset();bChainBullet=false;
        for(int32 Id:Ids)Controller->LandActionDiscard(Id);
    }
    // Reparte lo recién descartado: lo de la cadena se retiene y el resto (costes, manos) sale ya.
    TArray<int32> HoldChainDiscards(const TArray<int32>& Ids)
    {
        TArray<int32> Now;
        for(int32 Id:Ids)if(ChainCards.Contains(Id)&&Duel.Phase!=EHookDuelPhase::Finished)HeldDiscards.AddUnique(Id);else Now.Add(Id);
        return Now;
    }
    void LaunchChain(bool bBullet)
    {
        TArray<FChainFlight> New;const bool FromDuel=DuelZoom>.1f;
        if(bBullet&&bChainBullet)
        {
            bChainBullet=false;
            if(FromDuel&&!bRevealActive){FChainFlight F;F.bBullet=true;F.Card=DuelBullet;F.From=DuelBulletPos;F.FromW=DuelBulletW;F.FromAngle=-3;New.Add(F);}
        }
        for(int32 Id:HeldDiscards)
        {
            FChainFlight F;F.Card=Id;F.From=FVector2D(3015,1000);F.FromW=150;
            const int32 Row=DuelRow.FindLastByPredicate([&](const FDuelCard& C){return C.Card==Id&&C.State!=0;});
            const int32 Cell=TableRow.FindLastByPredicate([&](const FDuelCard& C){return C.Card==Id;});
            if(FromDuel&&Row!=INDEX_NONE)
            {
                const FDuelCard& C=DuelRow[Row];F.bCut=C.State==2;F.From=C.Pos;F.FromW=DuelCardW*(F.bCut?.94f:1.f);F.FromAngle=C.Serial%2?2.2f:-1.6f;DuelRow.RemoveAt(Row);
            }
            else if(Cell!=INDEX_NONE)
            {F.bCut=TableRow[Cell].State==2;F.From=TableRow[Cell].Pos;F.FromW=TableCardSize().X;}
            New.Add(F);
        }
        HeldDiscards.Reset();ChainCards.Reset();StackCut.Reset();StackDone.Reset();StackDoneAt=-100;
        // Las que ya estaban en el duelo sin nada que aterrizar (descarte barajado) se apagan con la escena.
        if(New.IsEmpty())return;
        const int32 N=New.Num();FVector2D Mid(0,0);for(const auto& F:New)Mid+=F.From/N;
        // En el duelo el abanico se cierra en el centro; en la mesa sale del panel hacia el paño.
        Mid=FromDuel?FVector2D(1920,DuelRowY-30):FMath::Lerp(Mid,DuelToScreen(FHookTableLayout::ActionDiscardCenter()),.45f)+FVector2D(0,-260);
        for(int32 I=0;I<N;++I){New[I].Index=I;New[I].Count=N;New[I].Born=AnimationTime;New[I].Fan=Mid+FVector2D((I-(N-1)*.5f)*FMath::Min(96.f,520.f/N),FMath::Abs(I-(N-1)*.5f)*10.f);}
        ChainFlights.RemoveAll([](const FChainFlight& F){return F.bLanded;});ChainFlights.Append(New);
        UE_LOG(LogTemp,Display,TEXT("HOC_CHAIN launch cards=%d bullet=%d duel=%d"),N-(New[0].bBullet?1:0),New[0].bBullet,FromDuel);
    }
    void TickChain()
    {
        if(!bDuel||!Controller.IsValid())return;
        if(bDuelOpen&&InDefenseFlow())bChainBullet=true;
        if(Duel.Phase==EHookDuelPhase::Finished){if(!HeldDiscards.IsEmpty()||!ChainFlights.IsEmpty()||bChainBullet){SettleChain();Deal.Discard=SettledDiscard();}return;}
        if(!ChainOpen()&&(!HeldDiscards.IsEmpty()||bChainBullet))LaunchChain(true);
        bool Landed=false;
        for(auto& F:ChainFlights)if(!F.bLanded&&ChainAge(F)>=ChainLandAt(F))
        {F.bLanded=true;if(!F.bBullet){Controller->LandActionDiscard(F.Card);Landed=true;}}
        if(Landed&&!bDuelRecycling)Deal.Discard=SettledDiscard();
        ChainFlights.RemoveAll([&](const FChainFlight& F){return ChainAge(F)>ChainLandAt(F)+.4f;});
    }
    // Dónde está la carta en cada momento: abanico, impulso hacia arriba y salto con una vuelta entera hasta la pila.
    void ChainPose(const FChainFlight& F,float Age,FVector2D& Pos,float& W,float& Angle) const
    {
        const float Zoom=DuelScale(),Spread=(F.Index-(F.Count-1)*.5f)*(F.Count>1?7.f:0.f),FanW=FMath::Clamp(F.FromW*.85f,210.f,330.f);
        const FVector2D To=DuelToScreen(F.bBullet?FHookTableLayout::BulletDiscardCenter():FHookTableLayout::ActionDiscardCenter());
        const float ToW=(F.bBullet?FHookTableLayout::BulletDiscardSize():FHookTableLayout::ActionDiscardSize()).X*Zoom,ToAngle=F.bBullet?-4.f:0.f;
        const float Join=DuelSmooth(Age/ChainGather),T=FMath::Clamp((Age-ChainGather-F.Index*ChainStagger)/ChainJump,0.f,1.f);
        if(T<=0){Pos=FMath::Lerp(F.From,F.Fan,Join);W=FMath::Lerp(F.FromW,FanW,Join);Angle=FMath::Lerp(F.FromAngle,Spread,Join);return;}
        const float Move=T*T*(3-2*T);const FVector2D High=FMath::Lerp(F.Fan,To,.45f)+FVector2D(0,-430);
        Pos=FMath::Lerp(FMath::Lerp(F.Fan,High,Move),FMath::Lerp(High,To,Move),Move);
        W=FMath::Lerp(FanW,ToW,Move)*(1.f+.14f*FMath::Sin(PI*T));
        Angle=FMath::Lerp(Spread,ToAngle+(To.X<F.Fan.X?-360.f:360.f),Move);
    }
    void DrawChainFlights(const FGeometry& G,FSlateWindowElementList& E,int32 L) const
    {
        for(const auto& F:ChainFlights)
        {
            const float Age=ChainAge(F),Land=ChainLandAt(F),After=Age-Land;const int32 Layer=L+FMath::Min(F.Index,6)*2;
            const FLinearColor Tint=F.bCut?Hex(TEXT("8D857C")):F.bBullet?Hex(TEXT("FF7A4A")):Hex(TEXT("E8B84A"));
            FVector2D Pos;float W,Angle;
            const int32 Type=FMath::Clamp(F.bBullet?F.Card:F.Card/4,0,F.bBullet?9:16);
            const TArray<FSlateBrush>& Faces=F.bBullet?BulletFaceBrushes:F.bCut&&HandDimBrushes.IsValidIndex(Type)&&HandDimBrushes[Type].GetResourceObject()?HandDimBrushes:HandBrushes;
            if(!Faces.IsValidIndex(Type)||!Faces[Type].GetResourceObject())continue;
            auto Face=[&](int32 K,float At,float Alpha)
            {
                ChainPose(F,At,Pos,W,Angle);const FVector2D S=F.bBullet?FVector2D(928,1216)*(W/768.f):FVector2D(W,W*DuelCardH/DuelCardW);
                const FSlateRenderTransform Turn{TQuat2<float>(FMath::DegreesToRadians(Angle))};
                if(Alpha>=1&&!F.bBullet)
                {
                    const FVector2D Shade(24,28),Rim(7,7);
                    FSlateDrawElement::MakeBox(E,K,G.ToPaintGeometry(S+Shade*2,FSlateLayoutTransform(Pos-S*.5f-Shade),Turn,FVector2f(.5f,.5f)),&CardFrameBrush,ESlateDrawEffect::None,FLinearColor(0,0,0,.25f));
                    FSlateDrawElement::MakeBox(E,K,G.ToPaintGeometry(S+Rim*2,FSlateLayoutTransform(Pos-S*.5f-Rim),Turn,FVector2f(.5f,.5f)),&CardFrameBrush,ESlateDrawEffect::None,Tint);
                }
                FSlateDrawElement::MakeBox(E,K+(Alpha>=1?1:0),G.ToPaintGeometry(S,FSlateLayoutTransform(Pos-S*.5f),Turn,FVector2f(.5f,.5f)),&Faces[Type],ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
            };
            if(After>=0)
            {
                // Aterriza: un aro que se abre y chispas cortas alrededor de la pila.
                const float T=FMath::Clamp(After/.4f,0.f,1.f);ChainPose(F,Land,Pos,W,Angle);FLinearColor C=Tint;if(After<.2f)Face(Layer,Land,.99f*(1-After/.2f)); // se funde con la carta de la pila
                C.A=.75f*FMath::Square(1-T);
                SignalCircle(G,E,Layer,Pos,W*(.62f+.5f*T),C,9*(1-T)+1);
                for(int32 I=0;I<8;++I){const float A=I*PI/4+.4f;const FVector2D D(FMath::Cos(A),FMath::Sin(A));SignalLines(G,E,Layer,{Pos+D*W*(.75f+.55f*T),Pos+D*W*(.75f+.55f*T+.16f*(1-T))},C,5);}
                continue;
            }
            // Estela: la propia carta, cada vez más tenue, mientras salta.
            if(Age>Land-ChainJump)for(int32 K=4;K>=1;--K)Face(Layer,FMath::Max(Land-ChainJump,Age-K*.035f),.20f-.04f*K);
            Face(Layer,Age,1.f);
        }
    }

    // --- Velo del duelo: todo lo que no está en juego queda a oscuras ---
    // Un plano 3D por encima de la mesa. Las dos figuras del duelo quedan debajo y se compensan en SyncRivalFigures.
    TWeakObjectPtr<AStaticMeshActor> VeilActor;TWeakObjectPtr<UMaterialInstanceDynamic> VeilMaterial;
    TStrongObjectPtr<UTexture2D> VeilClear,VeilSolid;
    static constexpr float VeilMax=.66f;
    float VeilAlpha() const {return bDuel&&MenuScreen==0&&VeilActor.IsValid()?VeilMax*DuelEase():0.f;}
    static UTexture2D* VeilTexture(uint8 Value)
    {
        UTexture2D* T=UTexture2D::CreateTransient(4,4,PF_B8G8R8A8);if(!T)return nullptr;
        T->SRGB=false;auto& Bulk=T->GetPlatformData()->Mips[0].BulkData;
        FMemory::Memset(Bulk.Lock(LOCK_READ_WRITE),Value,4*4*4);Bulk.Unlock();T->UpdateResource();return T;
    }
    void HideVeil(){if(VeilActor.IsValid())VeilActor->SetActorHiddenInGame(true);}
    void SyncVeil()
    {
        if(!Controller.IsValid()||!RivalMaterial.IsValid()||!RivalPlane.IsValid())return;
        if(!VeilActor.IsValid())
        {
            UWorld* World=Controller->GetWorld();if(!World)return;
            if(!VeilClear.IsValid()){VeilClear.Reset(VeilTexture(0));VeilSolid.Reset(VeilTexture(255));}
            FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            AStaticMeshActor* Actor=World->SpawnActor<AStaticMeshActor>(FVector(0,0,480),FRotator(0,90,0),Params);if(!Actor)return;
            UStaticMeshComponent* Mesh=Actor->GetStaticMeshComponent();
            Mesh->SetMobility(EComponentMobility::Movable);Mesh->SetStaticMesh(RivalPlane.Get());
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetCastShadow(false);Mesh->SetTranslucentSortPriority(60);
            UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(RivalMaterial.Get(),Actor);Mesh->SetMaterial(0,Mid);
            // Sin figura y con el brillo a pantalla completa: el material pinta un color liso con la opacidad de GlowStrength.
            Mid->SetTextureParameterValue(TEXT("Figure"),VeilClear.Get());Mid->SetTextureParameterValue(TEXT("Glow"),VeilSolid.Get());
            Mid->SetVectorParameterValue(TEXT("GlowColor"),FLinearColor(.004f,.0015f,.0015f,1));
            Actor->SetActorScale3D(FVector(44,26,1));VeilActor=Actor;VeilMaterial=Mid;
        }
        const float A=VeilAlpha();VeilActor->SetActorHiddenInGame(A<=.001f);
        if(VeilMaterial.IsValid())VeilMaterial->SetScalarParameterValue(TEXT("GlowStrength"),A);
    }
