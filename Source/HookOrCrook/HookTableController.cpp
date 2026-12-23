#include "HookTableController.h"
#include "UnrealClient.h"
#include "HookCardActor.h"
#include "HookRevealBurst.h"
#include "HookIllustratedBulletFX.h"
#include "HookBulletRevealFX.h"
#include "HookTableSignals.h"

#include "UObject/ConstructorHelpers.h"

#include "ShuffleMotion.h"
#include "HookDiceActor.h"
#include "TimerManager.h"
#include "Misc/Guid.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "InteractionState.h"
#include "TableLayout.h"
// Rediseño v1, etapa 3: posiciones del centro de la mesa (ver TableLayout.h).
static FVector HookActionDeck(float Z){return FHookTableLayout::World(FHookTableLayout::ActionDeckCenter(),Z);}
static FVector HookActionDiscard(float Z){return FHookTableLayout::World(FHookTableLayout::ActionDiscardCenter(),Z);}
static FVector HookDrum(float Z){return FHookTableLayout::World(FHookTableLayout::DrumCenter(),Z);}
static FVector HookBulletDiscard(float Z){return FHookTableLayout::World(FHookTableLayout::BulletDiscardCenter(),Z);}
static FQuat HookBulletDiscardTilt(){return FRotator(0,FHookTableLayout::BulletDiscardYaw,0).Quaternion();}

#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TableUi.h"
#include "Engine/Texture2D.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SViewport.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "HAL/IConsoleManager.h"

#if WITH_DEV_AUTOMATION_TESTS
// Development-only capture hook for PIE: "HookOrCrook.QA <scenario> [screenshot name]".
// Reuses the engine-driven RunActionUiSmoke scenarios; not reachable from the game UI.
static TWeakPtr<SHookFigmaTable> GHookQATable;
static void RunHookQA(const TArray<FString>& Args,UWorld* World)
{
    const TSharedPtr<SHookFigmaTable> Table=GHookQATable.Pin();
    if(!Table.IsValid()||!World){UE_LOG(LogTemp,Warning,TEXT("HOC_QA no table (start PIE first)"));return;}
    const FString Scenario=Args.Num()>0?Args[0]:TEXT("clean");
    const bool Passed=Table->RunActionUiSmoke(Scenario);
    UE_LOG(LogTemp,Display,TEXT("HOC_QA scenario=%s passed=%d"),*Scenario,Passed);
    if(Args.Num()>1)
    {
        const FString File=FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Args[1]+TEXT(".png"));
        const float Delay=Args.Num()>2?FCString::Atof(*Args[2]):3.f;
        FTimerHandle Handle;
        World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateLambda([File]
        {FScreenshotRequest::RequestScreenshot(File,true,false);UE_LOG(LogTemp,Display,TEXT("HOC_QA screenshot=%s"),*File);}),FMath::Max(.1f,Delay),false);
        // Cuarto y quinto: cuántas fotos seguidas y cada cuánto, con un bot en tu asiento a velocidad real (<nombre>_00.png…).
        const int32 Frames=Args.Num()>3?FCString::Atoi(*Args[3]):0;const float Every=Args.Num()>4?FCString::Atof(*Args[4]):.3f;
        if(Frames>0)Table->PlayLocalSeat(1.f);
        for(int32 I=0;I<Frames;++I)
        {
            const FString Shot=FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("%s_%02d.png"),*Args[1],I);FTimerHandle Film;
            World->GetTimerManager().SetTimer(Film,FTimerDelegate::CreateLambda([Shot]{FScreenshotRequest::RequestScreenshot(Shot,true,false);}),.1f+I*Every,false);
        }
    }
}
static FAutoConsoleCommandWithWorldAndArgs GHookQACommand(TEXT("HookOrCrook.QA"),
    TEXT("Development capture: HookOrCrook.QA <scenario> [screenshot name] [delay seconds] [frames] [seconds between frames]"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunHookQA));
// Partidas de prueba guiadas desde fuera (sin foco de teclado en la ventana de PIE):
// "HookOrCrook.Key Enter SpaceBar Two" envía esas teclas a la mesa; "HookOrCrook.Click X Y [right]" hace clic en
// coordenadas de diseño (3840 x 2160). Pasan por los mismos OnKeyDown/OnMouseButtonDown que un jugador.
static FGeometry HookDesignGeometry(){return FGeometry::MakeRoot(FVector2D(3840,2160),FSlateLayoutTransform());}
static void RunHookKeys(const TArray<FString>& Args,UWorld*)
{
    const TSharedPtr<SHookFigmaTable> Table=GHookQATable.Pin();
    if(!Table.IsValid()){UE_LOG(LogTemp,Warning,TEXT("HOC_INPUT no table (start PIE first)"));return;}
    for(const FString& Name:Args)
    {
        const FKey Key(*Name);
        if(!Key.IsValid()){UE_LOG(LogTemp,Warning,TEXT("HOC_INPUT unknown key %s"),*Name);continue;}
        const FKeyEvent Down(Key,FModifierKeysState(),0,false,0,0);
        const bool Handled=Table->OnKeyDown(HookDesignGeometry(),Down).IsEventHandled();
        Table->OnKeyUp(HookDesignGeometry(),Down);
        UE_LOG(LogTemp,Display,TEXT("HOC_INPUT key=%s handled=%d"),*Name,Handled);
    }
}
static void RunHookClick(const TArray<FString>& Args,UWorld*)
{
    const TSharedPtr<SHookFigmaTable> Table=GHookQATable.Pin();
    if(!Table.IsValid()||Args.Num()<2){UE_LOG(LogTemp,Warning,TEXT("HOC_INPUT usage: HookOrCrook.Click X Y [right]"));return;}
    const FVector2D P(FCString::Atof(*Args[0]),FCString::Atof(*Args[1]));
    const FKey Button=Args.Num()>2&&Args[2]==TEXT("right")?EKeys::RightMouseButton:EKeys::LeftMouseButton;
    const FPointerEvent Move(0,P,P,TSet<FKey>(),EKeys::Invalid,0,FModifierKeysState());
    const FPointerEvent Press(0,P,P,TSet<FKey>({Button}),Button,0,FModifierKeysState());
    const FPointerEvent Release(0,P,P,TSet<FKey>(),Button,0,FModifierKeysState());
    Table->OnMouseMove(HookDesignGeometry(),Move);
    const bool Handled=Table->OnMouseButtonDown(HookDesignGeometry(),Press).IsEventHandled();
    Table->OnMouseButtonUp(HookDesignGeometry(),Release);
    UE_LOG(LogTemp,Display,TEXT("HOC_INPUT click=%.0f,%.0f handled=%d"),P.X,P.Y,Handled);
}
// Mueve el puntero sin hacer clic (el puntero sobre la pila o una carta pausa el avance automático para leer).
static void RunHookMove(const TArray<FString>& Args,UWorld*)
{
    const TSharedPtr<SHookFigmaTable> Table=GHookQATable.Pin();
    if(!Table.IsValid()||Args.Num()<2){UE_LOG(LogTemp,Warning,TEXT("HOC_INPUT usage: HookOrCrook.Move X Y"));return;}
    const FVector2D P(FCString::Atof(*Args[0]),FCString::Atof(*Args[1]));
    Table->OnMouseMove(HookDesignGeometry(),FPointerEvent(0,P,P,TSet<FKey>(),EKeys::Invalid,0,FModifierKeysState()));
    UE_LOG(LogTemp,Display,TEXT("HOC_INPUT move=%.0f,%.0f"),P.X,P.Y);
}
static FAutoConsoleCommandWithWorldAndArgs GHookMoveCommand(TEXT("HookOrCrook.Move"),
    TEXT("Development input: HookOrCrook.Move <X> <Y> in design units (3840 x 2160)"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunHookMove));
static FAutoConsoleCommandWithWorldAndArgs GHookKeyCommand(TEXT("HookOrCrook.Key"),
    TEXT("Development input: HookOrCrook.Key <Key> [<Key> ...] (Enter, SpaceBar, Left, Right, One..Five, Escape, F, L)"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunHookKeys));
static FAutoConsoleCommandWithWorldAndArgs GHookClickCommand(TEXT("HookOrCrook.Click"),
    TEXT("Development input: HookOrCrook.Click <X> <Y> [right] in design units (3840 x 2160)"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunHookClick));
#endif

AHookTableGameMode::AHookTableGameMode()
{
    DefaultPawnClass=nullptr;
    PlayerControllerClass=AHookTableController::StaticClass();
}
void AHookTableController::BeginPlay()
{
    Super::BeginPlay();
    if(!IsLocalController())return;
    for(TActorIterator<ACameraActor> It(GetWorld());It;++It){SetViewTarget(*It);break;}
    for(int Id=0;Id<5;++Id)
    {
        const FString Path=FString::Printf(TEXT("/Game/HookOrCrook/Textures/TableUI/T_TableCard_%d.T_TableCard_%d"),Id,Id);
        UTexture2D* Texture=LoadObject<UTexture2D>(nullptr,*Path);
        if(!ensure(Texture))return;
        CardTextures.Add(Texture);
    }
    for(int Id=0;Id<5;++Id)
        FaceMaterials.Add(LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/HookOrCrook/Materials/TableUI/M_TableCard_%d"),Id)));
    BackMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/HookOrCrook/Materials/Cards/M_ActionBack"));
    FaceMaterials.Reset();
    for(int32 I=0;I<17;++I)
        FaceMaterials.Add(LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/HookOrCrook/Materials/Actions/M_Action_%02d"),I)));
    EdgeMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/HookOrCrook/Materials/M_CardEdges"));
    SelectedEdgeMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/HookOrCrook/Materials/M_Brass"));
    Dice=GetWorld()->SpawnActor<AHookDiceActor>(FHookTableLayout::World(FHookTableLayout::DieCenter(),120.f),FRotator::ZeroRotator);
    if(Dice)Dice->SetActorScale3D(FVector(FHookTableLayout::DieWidth/240.535f));
    if(Dice)for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
    {
        const auto Mat=It->GetStaticMeshComponent()->GetMaterial(0);
        if(Mat && Mat->GetName()==TEXT("M_TableDie"))It->SetActorHiddenInGame(true);
    }
    BulletDeck=FHookBulletDeckState(GetTypeHash(FGuid::NewGuid()));
    for(int32 I=0;I<10;++I)
        BulletMaterials.Add(LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/HookOrCrook/Materials/Bullets/M_Bullet_%02d"),I)));
    BulletBack=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/HookOrCrook/Materials/Cards/M_BulletBack"));
    for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
    {
        const auto Mat=It->GetStaticMeshComponent()->GetMaterial(0);
        if(Mat && Mat->GetName()==TEXT("M_TableBulletDeck")){BulletDeckVisual=*It;break;}
    }
    for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
    {
        const auto Mat=It->GetStaticMeshComponent()->GetMaterial(0);
        if(Mat&&Mat->GetName()==TEXT("M_TableActionDeck")){ActionDeckVisual=*It;break;}
    }
    for(int32 I=0;I<17;++I)InspectActionTextures.Add(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/HookOrCrook/Textures/Actions/T_Action_%02d"),I)));
    for(int32 I=0;I<10;++I)InspectBulletTextures.Add(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/HookOrCrook/Textures/Bullets/T_Bullet_%02d"),I)));
    for(int32 I=0;I<5;++I)BotPortraitTextures.Add(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/HookOrCrook/Textures/Bots/T_Bot_%02d"),I)));
    for(const TCHAR* Name:{TEXT("OpponentAvatar"),TEXT("OpponentBack"),TEXT("OpponentBackTilt")})
        OpponentTextures.Add(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/HookOrCrook/Textures/TableUI/T_%s"),Name)));
    // El tambor de revólver (widget de la mesa) reemplaza al mazo de balas visible.
    // Los mazos del mapa son estáticos: sin pasarlos a móviles, SetActorLocation no hace nada (aviso "Mobility").
    if(IsValid(BulletDeckVisual)){BulletDeckVisual->GetRootComponent()->SetMobility(EComponentMobility::Movable);BulletDeckVisual->SetActorLocation(HookDrum(12));BulletDeckVisual->SetActorHiddenInGame(true);}
    if(IsValid(ActionDeckVisual)){ActionDeckVisual->GetRootComponent()->SetMobility(EComponentMobility::Movable);ActionDeckVisual->SetActorLocation(HookActionDeck(12));}
    for(const TCHAR* Name:{TEXT("MenuArt"),TEXT("MenuLogo")})MenuTextures.Add(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/HookOrCrook/Textures/Menu/T_%s"),Name)));

    bShowMouseCursor=true;
    FInputModeUIOnly Mode;
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    SetInputMode(Mode);
    const TSharedRef<SHookFigmaTable> RulesTable=SNew(SHookFigmaTable).Controller(this);
    StopTableMusic=[Weak=TWeakPtr<SHookFigmaTable>(RulesTable)]{if(const auto Table=Weak.Pin())Table->StopMusic();};
    TableUI=SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
        [SNew(SBox).WidthOverride(3840).HeightOverride(2160)[RulesTable]];
    ConsoleCommand(TEXT("ShowFlag.Tonemapper 0"),false);
    ConsoleCommand(TEXT("ShowFlag.EyeAdaptation 0"),false);
    ConsoleCommand(TEXT("ShowFlag.Bloom 0"),false);
    GetWorld()->GetGameViewport()->AddViewportWidgetContent(TableUI.ToSharedRef(),10);
    UE_LOG(LogTemp,Display,TEXT("HOC_TABLE_UI_READY design=1163:449 cards=5"));
#if WITH_DEV_AUTOMATION_TESTS
    GHookQATable=RulesTable;
    FString Scenario;
    if(FParse::Value(FCommandLine::Get(),TEXT("HookActionUiQA="),Scenario))
    {
        const bool Passed=RulesTable->RunActionUiSmoke(Scenario);
        UE_LOG(LogTemp,Display,TEXT("HOC_ACTION_UI_SMOKE scenario=%s passed=%d"),*Scenario,Passed);
        if(Scenario==TEXT("fx_motion"))
        {
            FTimerHandle BulletTimer,DiceTimer;
            GetWorldTimerManager().SetTimer(BulletTimer,FTimerDelegate::CreateWeakLambda(this,[this]{RevealBullet();}),6.6f,false);
            GetWorldTimerManager().SetTimer(DiceTimer,FTimerDelegate::CreateWeakLambda(this,[this]{ShowRuleDie(0);}),7.4f,false);
        }
        if(Scenario==TEXT("rounded_discards"))
        {
            FTimerHandle PickTimer;
            GetWorldTimerManager().SetTimer(PickTimer,FTimerDelegate::CreateWeakLambda(this,[this]
            {
                bool Pickable=false;
                for(const auto& Pair:PhysicalCards)if(IsValid(Pair.Value)&&!Pair.Value->bPlayed&&!Pair.Value->IsHidden())
                {
                    FVector2D P;FHitResult Hit;
                    if(ProjectWorldLocationToScreen(Pair.Value->GetActorLocation(),P)&&GetHitResultAtScreenPosition(P,ECC_Visibility,false,Hit))
                        if(auto Card=Cast<AHookCardActor>(Hit.GetActor()))Pickable|=!Card->bPlayed&&!Card->IsHidden();
                }
                UE_LOG(LogTemp,Display,TEXT("HOC_ROUNDED_CARD_PICKABLE passed=%d"),Pickable);
            }),6.f,false);
        }
        if(Scenario==TEXT("explosion"))
        {
            FTimerHandle RevealTimer,HoldTimer,FinishTimer;
            GetWorldTimerManager().SetTimer(RevealTimer,FTimerDelegate::CreateWeakLambda(this,[this]
            {BulletDeck.DrawPile.Remove(6);BulletDeck.DrawPile.Add(6);RevealBullet();}),6.2f,false);
            FTimerHandle BlastTimer;
            GetWorldTimerManager().SetTimer(BlastTimer,FTimerDelegate::CreateWeakLambda(this,[this]{StartBlast();}),7.4f,false);
            GetWorldTimerManager().SetTimer(HoldTimer,FTimerDelegate::CreateWeakLambda(this,[this]
            {UE_LOG(LogTemp,Display,TEXT("HOC_EXPLOSION_HOLDS_REVEAL passed=%d"),IsBulletRevealing()&&!RevealBullet());}),7.7f,false);
            GetWorldTimerManager().SetTimer(FinishTimer,FTimerDelegate::CreateWeakLambda(this,[this]
            {UE_LOG(LogTemp,Display,TEXT("HOC_EXPLOSION_FINISHED passed=%d"),!IsBulletRevealing()&&IsValid(RevealedBullet)&&BulletDeck.Discard.Contains(6));FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/ExplosionFinished.png"),true,false);}),9.4f,false);
        }
        if(Scenario==TEXT("explosion")&&FParse::Param(FCommandLine::Get(),TEXT("HookCaptureExplosion")))
        {
            for(int32 Frame=0;Frame<40;++Frame)
            {
                FTimerHandle FrameTimer;
                GetWorldTimerManager().SetTimer(FrameTimer,FTimerDelegate::CreateWeakLambda(this,[Frame]
                {FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("ExplosionFrame_%02d.png"),Frame),true,false);}),6.f+Frame*.08f,false);
            }
        }
        FTimerHandle ScreenshotTimer,ExitTimer;
        if(!FParse::Param(FCommandLine::Get(),TEXT("HookCaptureExplosion")))GetWorldTimerManager().SetTimer(ScreenshotTimer,FTimerDelegate::CreateWeakLambda(this,[Scenario]
        {FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(TEXT("ActionUI_")+Scenario+TEXT(".png")),true,false);}),8.f,false);
        GetWorldTimerManager().SetTimer(ExitTimer,FTimerDelegate::CreateWeakLambda(this,[this]{ConsoleCommand(TEXT("quit"));}),11.f,false);
    }
#endif
}
void AHookTableController::EndPlay(const EEndPlayReason::Type Reason)
{
    if(TableUI.IsValid() && GetWorld() && GetWorld()->GetGameViewport())GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(TableUI.ToSharedRef());
    GetWorldTimerManager().ClearTimer(RestockTimer);
    GetWorldTimerManager().ClearTimer(ShuffleTimer);
    if(IsValid(ActiveRevealFX))ActiveRevealFX->Destroy();
    if(IsValid(ActiveIllustration))ActiveIllustration->Destroy();
    if(IsValid(ActiveBulletFX))ActiveBulletFX->Destroy();
    if(IsValid(TableSignals))TableSignals->Destroy();
    if(StopTableMusic)StopTableMusic();
    StopTableMusic=nullptr;TableUI.Reset();
    Super::EndPlay(Reason);
}





static FVector2D HookViewportPoint(const APlayerController* PC,FVector2D Absolute)
{
    const auto Widget=PC->GetWorld()->GetGameViewport()->GetGameViewportWidget();
    return Widget.IsValid()?Widget->GetCachedGeometry().AbsoluteToLocal(Absolute):Absolute;
}
void AHookTableController::HideTableSignals()
{
    if(IsValid(TableSignals))TableSignals->SetActorHiddenInGame(true);
}
void AHookTableController::UpdateTableSignals(FVector2D Token,FVector2D From,FVector2D To,float ArrowAge)
{
    auto WorldPoint=[&](FVector2D Absolute,FVector& Out)
    {
        const FVector2D Screen=HookViewportPoint(this,Absolute);FVector Origin,Direction;
        if(!DeprojectScreenPositionToWorld(Screen.X,Screen.Y,Origin,Direction)||FMath::Abs(Direction.Z)<.01f)return false;
        Out=Origin+Direction*((180.f-Origin.Z)/Direction.Z);return !Out.ContainsNaN();
    };
    FVector T,A,B;if(!WorldPoint(Token,T)||!WorldPoint(From,A)||!WorldPoint(To,B)){HideTableSignals();return;}
    if(!IsValid(TableSignals))TableSignals=GetWorld()->SpawnActor<AHookTableSignals>();
    if(!TableSignals)return;
    TableSignals->SetActorHiddenInGame(false);TableSignals->UpdatePresentation(T,A,B,ArrowAge);
}
void AHookTableController::BeginHandLayout()
{
    for(auto& Pair:PhysicalCards)if(IsValid(Pair.Value) && !Pair.Value->bPlayed){Pair.Value->SetActorHiddenInGame(true);Pair.Value->SetActorEnableCollision(false);}
}
// Rediseño v1, etapa 4: caras de la mano jugables (borde latón) y apagadas (gris al 85 %, brillo al 45 %).
// Materiales de Scripts/apply_redesign_hand.py; se cargan una vez y se conservan.
static UMaterialInterface* HookHandFace(int32 Type,bool Play)
{
    static TArray<TStrongObjectPtr<UMaterialInterface>> PlayFaces,DimFaces;
    TArray<TStrongObjectPtr<UMaterialInterface>>& Faces=Play?PlayFaces:DimFaces;
    if(Faces.IsEmpty())for(int32 I=0;I<17;++I)
        Faces.Emplace(LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/HookOrCrook/Materials/Redesign/Hand/%s_%02d"),Play?TEXT("M_ActionPlay"):TEXT("M_ActionDim"),I)));
    return Faces.IsValidIndex(Type)?Faces[Type].Get():nullptr;
}
void AHookTableController::DisplayPhysicalCard(int32 Id,FVector2D AbsoluteCenter,FVector2D AbsoluteSize,float Angle,bool Raised,bool Selected,int32 Order,bool FaceDown,bool Playable,bool Dimmed)
{
    AHookCardActor* Card=PhysicalCards.FindRef(Id);
    const bool NewCard=!IsValid(Card);
    if(NewCard){Card=GetWorld()->SpawnActor<AHookCardActor>();Card->CardId=Id;PhysicalCards.Add(Id,Card);}
    FVector Origin,Direction,SideOrigin,SideDirection;
    const FVector2D Screen=HookViewportPoint(this,AbsoluteCenter),Side=HookViewportPoint(this,AbsoluteCenter+AbsoluteSize);
    if(!DeprojectScreenPositionToWorld(Screen.X,Screen.Y,Origin,Direction))return;
    if(!DeprojectScreenPositionToWorld(Side.X,Side.Y,SideOrigin,SideDirection))return;
    if(Origin.ContainsNaN() || Direction.ContainsNaN() || SideDirection.ContainsNaN() || FMath::Abs(Direction.Z)<0.01f || FMath::Abs(SideDirection.Z)<0.01f)return;
    const float Height=140.f+float(Order)*3.f+(Raised?260.f:0.f);
    const FVector Position=Origin+Direction*((Height-Origin.Z)/Direction.Z);
    const FVector Other=SideOrigin+SideDirection*((Height-SideOrigin.Z)/SideDirection.Z);
    const FVector2D Size(FMath::Abs(Other.Y-Position.Y),FMath::Abs(Other.X-Position.X));
    if(Position.ContainsNaN() || !FMath::IsFinite(Size.X) || !FMath::IsFinite(Size.Y) || Size.X<1 || Size.Y<1)return;
    const FQuat Facing=FRotator(0,90,0).Quaternion();
    const FQuat Rotation=Facing*FQuat(FVector::UpVector,Angle);
    Card->SetActorHiddenInGame(false);Card->SetActorEnableCollision(!FaceDown);
    UMaterialInterface* Face=FaceDown?BackMaterial.Get():FaceMaterials[(Id/4)%FaceMaterials.Num()].Get();
    if(!FaceDown&&(Selected||Playable)){if(UMaterialInterface* Brass=HookHandFace((Id/4)%17,true))Face=Brass;}
    else if(!FaceDown&&Dimmed){if(UMaterialInterface* Dim=HookHandFace((Id/4)%17,false))Face=Dim;}
    Card->SetAppearance(Face,BackMaterial,EdgeMaterial);
    Card->SetPose(Position,Rotation,Size,Selected);
    if(NewCard)Card->StartDeal(HookActionDeck(220));
}
int32 AHookTableController::PickPhysicalCard(FVector2D AbsolutePosition) const
{
    FHitResult Hit;
    if(GetHitResultAtScreenPosition(HookViewportPoint(this,AbsolutePosition),ECC_Visibility,false,Hit))
        if(const auto Card=Cast<AHookCardActor>(Hit.GetActor()))if(!Card->bPlayed && !Card->IsHidden() && !Card->IsDealing())return Card->CardId;
    return INDEX_NONE;
}
void AHookTableController::PlayPhysicalCard(int32 Id)
{
    DiscardActionHand(TArray<int32>{Id});
}
void AHookTableController::DiscardActionHand(const TArray<int32>& Ids)
{
    for(int32 I=0;I<Ids.Num();++I)
    {
        AHookCardActor* Card=PhysicalCards.FindRef(Ids[I]);
        // A remote card is instantiated only AFTER it has become public (played/discarded).
        if(!IsValid(Card))
        {
            Card=GetWorld()->SpawnActor<AHookCardActor>();
            if(!Card)continue;
            Card->CardId=Ids[I];PhysicalCards.Add(Ids[I],Card);Card->bPlayed=true;
            Card->SetActorEnableCollision(false);
            Card->SetAppearance(FaceMaterials[(Ids[I]/4)%FaceMaterials.Num()],BackMaterial,EdgeMaterial);
            ActionDiscardIds.Add(Ids[I]);bHasPlayedAction=true;
            Card->StartReveal(RemoteDiscardFrom,HookActionDiscard(100+ActionDiscardIds.Num()*2.f),FVector2D(120,172),FHookTableLayout::ActionDiscardSize(),FSimpleDelegate());
        }
        else
        {
            ActionDiscardIds.Add(Ids[I]);bHasPlayedAction=true;
            Card->StartDiscard(HookActionDiscard(100+ActionDiscardIds.Num()*2.f),I*.055f);
        }
    }
}
void AHookTableController::SetActionDeckVisible(bool Visible)
{if(IsValid(ActionDeckVisual))ActionDeckVisual->SetActorHiddenInGame(!Visible);}
void AHookTableController::StartActionRestock()
{
    const int32 Count=ActionDiscardIds.Num();
    for(int32 I=Count-1;I>=0;--I)if(auto Card=PhysicalCards.FindRef(ActionDiscardIds[I]))
        Card->StartRestock(HookActionDeck(30+(Count-I)*2.f),(Count-1-I)*FHookRevealMotion::RewindStagger);
    UE_LOG(LogTemp,Display,TEXT("HOC_ACTION_REWIND cards=%d"),Count);
}
void AHookTableController::ShuffleActions()
{
    bHasPlayedAction=false;
    for(int32 I=0;I<ActionDiscardIds.Num();++I)if(auto Card=PhysicalCards.FindRef(ActionDiscardIds[I]))Card->StartShuffle(I,ActionDiscardIds.Num());
    UE_LOG(LogTemp,Display,TEXT("HOC_ACTION_SHUFFLE cards=%d"),ActionDiscardIds.Num());
}
void AHookTableController::FinishActionRestock()
{
    for(int32 Id:ActionDiscardIds)RemovePhysicalCard(Id);
    ActionDiscardIds.Reset();bHasPlayedAction=false;SetActionDeckVisible(true);
    UE_LOG(LogTemp,Display,TEXT("HOC_ACTION_RESTOCK_COMPLETE"));
}
void AHookTableController::RemovePhysicalCard(int32 Id)
{
    if(auto Card=PhysicalCards.FindRef(Id))Card->Destroy();
    PhysicalCards.Remove(Id);
    bHasPlayedAction=false;
    for(const auto& Pair:PhysicalCards)if(IsValid(Pair.Value)&&Pair.Value->bPlayed){bHasPlayedAction=true;break;}
}
void AHookTableController::ReconcileActionDiscard(const TArray<int32>& Ids)
{
    // Draw-and-discard effects can leave a new discard after a recycle in the same resolution.
    const auto Old=ActionDiscardIds;
    for(int32 Id:Old)if(!Ids.Contains(Id))RemovePhysicalCard(Id);
    ActionDiscardIds=Ids;bHasPlayedAction=!Ids.IsEmpty();
    for(int32 I=0;I<Ids.Num();++I)
    {
        const int32 Id=Ids[I];auto Card=PhysicalCards.FindRef(Id);
        if(!IsValid(Card)){Card=GetWorld()->SpawnActor<AHookCardActor>();if(!Card)continue;PhysicalCards.Add(Id,Card);}
        Card->CardId=Id;Card->bPlayed=true;Card->SetActorHiddenInGame(false);Card->SetActorEnableCollision(false);
        Card->SetAppearance(FaceMaterials[Id/4],BackMaterial,EdgeMaterial);
        Card->SetPose(HookActionDiscard(102+I*2.f),FRotator(0,90,0).Quaternion(),FHookTableLayout::ActionDiscardSize(),false);
    }
}
void AHookTableController::LandActionDiscard(int32 Id)
{
    if(ActionDiscardIds.Contains(Id)||!FaceMaterials.IsValidIndex(Id/4))return;
    RemovePhysicalCard(Id); // la de tu mano sigue oculta en su sitio: se crea de nuevo para que no venga deslizándose
    auto Card=GetWorld()->SpawnActor<AHookCardActor>();if(!Card)return;
    PhysicalCards.Add(Id,Card);ActionDiscardIds.Add(Id);bHasPlayedAction=true;
    Card->CardId=Id;Card->bPlayed=true;Card->SetActorEnableCollision(false);
    Card->SetAppearance(FaceMaterials[Id/4],BackMaterial,EdgeMaterial);
    Card->SetPose(HookActionDiscard(100+ActionDiscardIds.Num()*2.f),FRotator(0,90,0).Quaternion(),FHookTableLayout::ActionDiscardSize(),false);
    Card->Tick(0.f); // toma ya su tamaño: sin esto se veía un fotograma en gris
}
void AHookTableController::ResetPhysicalCards()
{
    for(auto& Pair:PhysicalCards)if(IsValid(Pair.Value))Pair.Value->Destroy();PhysicalCards.Empty();bHasPlayedAction=false;
}






bool AHookTableController::RollDie(){return IsValid(Dice)&&Dice->Roll();}
bool AHookTableController::IsDieRolling() const {return IsValid(Dice)&&Dice->IsRolling();}
bool AHookTableController::HasDieResult() const {return IsValid(Dice)&&Dice->GetLastFace()!=INDEX_NONE;}
FString AHookTableController::DieStatus() const
{
    if(IsDieRolling())return TEXT("Lanzando...");
    if(!HasDieResult())return TEXT("Lanzar dado");
    return FHookDiceState::IsMarked(Dice->GetLastFace())?TEXT("ÉXITO"):TEXT("FALLO");
}

bool AHookTableController::DieSucceeded() const {return HasDieResult()&&FHookDiceState::IsMarked(Dice->GetLastFace());}
bool AHookTableController::IsBulletRevealing() const {return BulletDeck.bRevealing||IsValid(ActiveIllustration);}
void AHookTableController::SetTableZoom(float Zoom)
{
    ACameraActor* View=Cast<ACameraActor>(GetViewTarget());if(!View)return;
    UCameraComponent* Camera=View->GetCameraComponent();if(!Camera)return;
    if(TableOrthoWidth<=0)TableOrthoWidth=Camera->OrthoWidth;
    Camera->SetOrthoWidth(TableOrthoWidth/FMath::Max(.1f,Zoom));
}
void AHookTableController::SetRevealOverlay(bool bOn)
{
    if(bRevealOverlay==bOn)return;
    bRevealOverlay=bOn;
    // Al apagarse, la carta 3D reaparece solo si ya terminó su vuelo; si no, aparece al terminarlo (ver RevealBullet).
    // Invisible pero no oculta: una carta oculta deja de avanzar en su Tick y la revelación nunca terminaría.
    if(IsValid(RevealedBullet)&&RevealedBullet->GetRootComponent()&&(bOn||!BulletDeck.bRevealing))RevealedBullet->GetRootComponent()->SetVisibility(!bOn,true);
    if(IsValid(ActiveBulletFX)){if(bOn)ActiveBulletFX->SetActorHiddenInGame(true);else ActiveBulletFX->Destroy();}
}
bool AHookTableController::RevealBullet()
{
    if(IsBulletRevealing()||BulletDeck.bRestocking||BulletDeck.DrawPile.IsEmpty()||!BulletBack||BulletMaterials.Num()!=10)return false;
    for(auto Material:BulletMaterials)if(!Material)return false;
    auto NewCard=GetWorld()->SpawnActor<AHookCardActor>();
    if(!NewCard)return false;
    if(!BulletDeck.Reveal()){NewCard->Destroy();return false;}
    if(IsValid(BulletDeckVisual))BulletDeckVisual->SetActorHiddenInGame(true);
    BulletDiscardActors.Add(NewCard);
    if(IsValid(RevealedBullet)&&RevealedBullet->GetRootComponent())RevealedBullet->GetRootComponent()->SetVisibility(true,true); // la anterior ya no está en juego
    RevealedBullet=NewCard;NewCard->bPlayed=true;NewCard->SetActorEnableCollision(false);
    NewCard->SetAppearance(BulletMaterials[FHookBulletDeckState::TypeOf(BulletDeck.Current)],BulletBack,EdgeMaterial);
    BulletRevealStarted=GetWorld()->GetTimeSeconds();
    NewCard->StartReveal(HookDrum(30),
        HookBulletDiscard(100.f+BulletDiscardActors.Num()*2.f),
        FVector2D(150,214),FHookTableLayout::BulletDiscardSize(),
        FSimpleDelegate::CreateWeakLambda(this,[this]
        {
            BulletDeck.Finish();
            if(IsValid(RevealedBullet))
            {
                RevealedBullet->SetPose(RevealedBullet->GetActorLocation(),HookBulletDiscardTilt(),FHookTableLayout::BulletDiscardSize(),false);
                if(RevealedBullet->GetRootComponent())RevealedBullet->GetRootComponent()->SetVisibility(!bRevealOverlay,true);
                if(IsValid(ActiveRevealFX))ActiveRevealFX->Destroy();
                if(IsValid(ActiveIllustration))ActiveIllustration->Destroy();
                // @#$%! estalla después, cuando todos han pasado (StartBlast).
                if(!bRevealOverlay&&CurrentBulletType()!=2)
                {
                    // Cada bala tiene su propia animación en la mesa (16/12/2026); no retiene el turno.
                    // Con la escena de revelación encima no hace falta: la escena ya tiene la suya.
                    if(IsValid(ActiveBulletFX))ActiveBulletFX->Destroy();
                    ActiveBulletFX=GetWorld()->SpawnActor<AHookBulletRevealFX>(RevealedBullet->GetActorLocation()+FVector(0,0,5),RevealedBullet->GetActorRotation());
                    if(IsValid(ActiveBulletFX))ActiveBulletFX->Setup(CurrentBulletType());
                    UE_LOG(LogTemp,Display,TEXT("HOC_BULLET_FX_STARTED type=%d duration=%.2f"),CurrentBulletType(),AHookBulletRevealFX::Duration);
                }
            }
            UE_LOG(LogTemp,Display,TEXT("HOC_BULLET_REVEALED physical=%d type=%d remaining=%d"),BulletDeck.Current,FHookBulletDeckState::TypeOf(BulletDeck.Current),BulletDeck.DrawPile.Num());
        }));
    return true;
}
bool AHookTableController::RestockBullets()
{
    if(IsBulletRevealing()||!BulletDeck.BeginRestock())return false;
    BulletRevealStarted=-100;
    const int32 Count=BulletDiscardActors.Num();
    for(int32 I=Count-1;I>=0;--I)
        if(IsValid(BulletDiscardActors[I]))BulletDiscardActors[I]->StartRestock(
            HookDrum(30.f+(Count-I)*2.f),(Count-1-I)*FHookRevealMotion::RewindStagger);
    GetWorldTimerManager().SetTimer(RestockTimer,FTimerDelegate::CreateWeakLambda(this,[this]
    {
        bBulletShuffling=true;
        for(int32 I=0;I<BulletDiscardActors.Num();++I)
            if(IsValid(BulletDiscardActors[I]))BulletDiscardActors[I]->StartShuffle(I,BulletDiscardActors.Num());
        UE_LOG(LogTemp,Display,TEXT("HOC_BULLET_SHUFFLE_STARTED cards=%d"),BulletDiscardActors.Num());
        GetWorldTimerManager().SetTimer(ShuffleTimer,FTimerDelegate::CreateWeakLambda(this,[this]
        {
            BulletDeck.FinishRestock();bBulletShuffling=false;
            for(auto Card:BulletDiscardActors)if(IsValid(Card))Card->Destroy();
            BulletDiscardActors.Empty();RevealedBullet=nullptr;
            if(IsValid(BulletDeckVisual))BulletDeckVisual->SetActorHiddenInGame(true);
            UE_LOG(LogTemp,Display,TEXT("HOC_BULLET_RESTOCKED remaining=%d discard=%d"),BulletDeck.DrawPile.Num(),BulletDeck.Discard.Num());
        }),FHookShuffleMotion::Duration+.08f,false);
    }),FHookRevealMotion::RewindDuration+.08f+FMath::Max(0,Count-1)*FHookRevealMotion::RewindStagger,false);
    return true;
}

FString AHookTableController::BulletStatus() const
{
    if(bBulletShuffling)return TEXT("Barajando...");
    if(BulletDeck.bRestocking)return TEXT("Rebobinando...");
    if(BulletDeck.bRevealing)return TEXT("Revelando...");
    return BulletDeck.DrawPile.IsEmpty()?TEXT("Recargar mazo"):TEXT("Revelar bala");
}


float AHookTableController::BulletRevealAge() const {return float(GetWorld()->GetTimeSeconds()-BulletRevealStarted);}

void AHookTableController::ResetMatchPresentation()
{
    GetWorldTimerManager().ClearTimer(RestockTimer);GetWorldTimerManager().ClearTimer(ShuffleTimer);
    if(IsValid(ActiveRevealFX))ActiveRevealFX->Destroy();
    if(IsValid(ActiveIllustration))ActiveIllustration->Destroy();
    if(IsValid(ActiveBulletFX))ActiveBulletFX->Destroy();
    ActiveRevealFX=nullptr;ActiveBulletFX=nullptr;
    if(IsValid(TableSignals))TableSignals->Destroy();
    TableSignals=nullptr;
    ResetPhysicalCards();ActionDiscardIds.Reset();
    for(auto Card:BulletDiscardActors)if(IsValid(Card))Card->Destroy();
    BulletDiscardActors.Reset();RevealedBullet=nullptr;bBulletShuffling=false;BulletRevealStarted=-100;
    BulletDeck=FHookBulletDeckState(GetTypeHash(FGuid::NewGuid()));
    if(IsValid(BulletDeckVisual))BulletDeckVisual->SetActorHiddenInGame(true);
    SetActionDeckVisible(true);
}

void AHookTableController::StartBlast()
{
    if(!IsValid(RevealedBullet))return;
    if(IsValid(ActiveIllustration))ActiveIllustration->Destroy();
    ActiveIllustration=GetWorld()->SpawnActor<AHookIllustratedBulletFX>(RevealedBullet->GetActorLocation()+FVector(0,0,5),RevealedBullet->GetActorRotation());
    UE_LOG(LogTemp,Display,TEXT("HOC_ILLUSTRATED_EXPLOSION_STARTED duration=%.2f"),AHookIllustratedBulletFX::Duration);
}

bool AHookTableController::ShowRuleDie(int32 Face){return IsValid(Dice)&&Dice->RollTo(Face);}
void AHookTableController::RefreshBulletRulesPresentation()
{
    for(auto Card:BulletDiscardActors)if(IsValid(Card))Card->Destroy();
    BulletDiscardActors.Reset();RevealedBullet=nullptr;
    for(int32 Id:BulletDeck.Discard)
    {
        auto Card=GetWorld()->SpawnActor<AHookCardActor>();if(!Card)continue;
        Card->bPlayed=true;Card->SetActorEnableCollision(false);
        Card->SetAppearance(BulletMaterials[FHookBulletDeckState::TypeOf(Id)],BulletBack,EdgeMaterial);
        Card->SetPose(HookBulletDiscard(102+BulletDiscardActors.Num()*2.f),HookBulletDiscardTilt(),FHookTableLayout::BulletDiscardSize(),false);
        BulletDiscardActors.Add(Card);RevealedBullet=Card;
    }
    if(bRevealOverlay&&IsValid(RevealedBullet)&&RevealedBullet->GetRootComponent())RevealedBullet->GetRootComponent()->SetVisibility(false,true);
    if(IsValid(BulletDeckVisual))BulletDeckVisual->SetActorHiddenInGame(true);
}
