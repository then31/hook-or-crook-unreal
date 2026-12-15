#include "HookCardActor.h"
#include "RevealMotion.h"
#include "ShuffleMotion.h"
#include "RoundedCardMesh.h"
#include "InitialDealState.h"
#include "TableLayout.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInterface.h"
AHookCardActor::AHookCardActor()
{
    PrimaryActorTick.bCanEverTick=true;
    auto Root=CreateDefaultSubobject<USceneComponent>(TEXT("CardRoot"));SetRootComponent(Root);
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CardStock"));Body->SetupAttachment(Root);
    Front=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PrintedFace"));Front->SetupAttachment(Root);
    Back=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PrintedBack"));Back->SetupAttachment(Root);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane"));
    Shadow=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HandShadow"));Shadow->SetupAttachment(Root);
    Shadow->SetStaticMesh(Plane.Object);Shadow->SetCollisionEnabled(ECollisionEnabled::NoCollision);Shadow->CastShadow=false;
    Shadow->SetRelativeLocation(FVector(10,-16,-2));Shadow->SetVisibility(false);
    Body->SetStaticMesh(Cube.Object);Front->SetStaticMesh(Plane.Object);Back->SetStaticMesh(Plane.Object);
    Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Body->SetCollisionResponseToAllChannels(ECR_Ignore);Body->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Front->SetCollisionEnabled(ECollisionEnabled::NoCollision);Back->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Front->SetRelativeLocation(FVector(0,0,0.86));Back->SetRelativeLocation(FVector(0,0,-0.86));Back->SetRelativeRotation(FRotator(180,0,0));
    Body->CastShadow=true;Front->CastShadow=true;Back->CastShadow=true;
}
void AHookCardActor::SetAppearance(UMaterialInterface* FaceMaterial,UMaterialInterface* BackMaterial,UMaterialInterface* EdgeMaterial)
{
    if(auto Stock=HookRoundedCardStock())Body->SetStaticMesh(Stock);
    Body->SetVisibility(true);
    Front->SetMaterial(0,FaceMaterial);Back->SetMaterial(0,BackMaterial);Body->SetMaterial(0,EdgeMaterial);
}
void AHookCardActor::SetPose(FVector Position,FQuat Rotation,FVector2D Size,bool Selected)
{
    GoalPosition=Position;GoalRotation=Rotation;GoalSize=Size;
    if(!bInitialized){SetActorLocationAndRotation(Position,Rotation);CurrentSize=Size;bInitialized=true;}
}
void AHookCardActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(IsHidden())return;
    if(bDiscardRunning)
    {
        DiscardElapsed+=FMath::Max(0.f,DeltaSeconds);
        const float T=FMath::Clamp(DiscardElapsed/.52f,0.f,1.f);
        const float Move=FHookRevealMotion::Smooth(T),Arc=FMath::Square(FMath::Sin(PI*T));
        SetActorLocationAndRotation(FMath::Lerp(DiscardFrom,GoalPosition,Move)+FVector(0,-55*Arc,235*Arc),
            FQuat::Slerp(DiscardRotation,GoalRotation,Move)*FQuat(FVector::UpVector,.10f*Arc)*FQuat(FVector::RightVector,.15f*Arc));
        CurrentSize=FMath::Lerp(DiscardSize,GoalSize,Move);
        if(T>=1)bDiscardRunning=false;
    }
    else if(bDealRunning)
    {
        DealElapsed+=FMath::Max(0.f,DeltaSeconds);
        const float T=FMath::Clamp(DealElapsed/FHookInitialDealState::Flight,0.f,1.f);
        const float Move=FHookRevealMotion::Smooth(T),Arc=FMath::Square(FMath::Sin(PI*T));
        const FQuat BackFacing=FRotator(0,90,0).Quaternion()*FQuat(FVector::RightVector,PI);
        SetActorLocationAndRotation(FMath::Lerp(DealFrom,GoalPosition,Move)+FVector(0,0,200*Arc),FQuat::Slerp(BackFacing,GoalRotation,FHookRevealMotion::Smooth((T-.12f)/.76f)));
        CurrentSize=FMath::Lerp(FVector2D(240.585f,343.693f),GoalSize,Move);
        if(T>=1.f)bDealRunning=false;
    }
    else if(bShuffleRunning)
    {
        ShuffleElapsed+=FMath::Max(0.f,DeltaSeconds);
        const auto Pose=FHookShuffleMotion::Sample(ShuffleElapsed,ShuffleOrigin,ShuffleIndex,ShuffleCount);
        SetActorLocationAndRotation(Pose.Position,Pose.Rotation);CurrentSize=Pose.Size;
        if(ShuffleElapsed>=FHookShuffleMotion::Duration)
        {bShuffleRunning=false;GoalPosition=Pose.Position;GoalRotation=Pose.Rotation;GoalSize=Pose.Size;}
    }
    else if(!bRevealRunning)
    {
    SetActorLocationAndRotation(FMath::VInterpTo(GetActorLocation(),GoalPosition,DeltaSeconds,13.f),FMath::QInterpTo(GetActorQuat(),GoalRotation,DeltaSeconds,13.f));
    CurrentSize=FMath::Vector2DInterpTo(CurrentSize,GoalSize,DeltaSeconds,13.f);
    }
    else
    {
        RevealElapsed+=FMath::Max(0.f,DeltaSeconds);
        const auto Pose=FHookRevealMotion::Sample(bRestockMotion?FHookRevealMotion::Duration-RevealElapsed*(FHookRevealMotion::Duration/FHookRevealMotion::RewindDuration):RevealElapsed,RevealFrom,RevealTo,RevealFromSize,RevealToSize);
        SetActorLocationAndRotation(Pose.Position,Pose.Rotation);CurrentSize=Pose.Size;
        if(RevealElapsed>=(bRestockMotion?FHookRevealMotion::RewindDuration:FHookRevealMotion::Duration))
        {
            bRevealRunning=false;GoalPosition=Pose.Position;GoalRotation=Pose.Rotation;GoalSize=Pose.Size;
            RevealCompleted.ExecuteIfBound();RevealCompleted.Unbind();
        }
    }
    Shadow->SetVisibility(!bPlayed&&!bDealRunning);
    Shadow->SetRelativeScale3D(FVector((CurrentSize.X+42)/100,(CurrentSize.Y+42)/100,1));
    Body->SetRelativeScale3D(FVector((CurrentSize.X-.8)/100,(CurrentSize.Y-.8)/100,0.017));
    Front->SetRelativeScale3D(FVector(CurrentSize.X/100,CurrentSize.Y/100,1));
    Back->SetRelativeScale3D(FVector(CurrentSize.X/100,CurrentSize.Y/100,1));
}

void AHookCardActor::StartDeal(FVector From)
{
    Shadow->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/HookOrCrook/Materials/M_HandShadow")));
    DealFrom=From;DealElapsed=0;bDealRunning=true;
    Back->SetRelativeRotation(FQuat(FVector::RightVector,PI));
    SetActorLocationAndRotation(From,FRotator(0,90,0).Quaternion()*FQuat(FVector::RightVector,PI));
    CurrentSize=FVector2D(240.585f,343.693f);
    Front->SetRelativeScale3D(FVector(CurrentSize.X/100,CurrentSize.Y/100,1));
    Back->SetRelativeScale3D(FVector(CurrentSize.X/100,CurrentSize.Y/100,1));
}

void AHookCardActor::StartShuffle(int32 Index,int32 Count)
{
    ShuffleOrigin=GetActorLocation();ShuffleIndex=Index;ShuffleCount=Count;
    ShuffleElapsed=0;bShuffleRunning=true;bRevealRunning=false;
}

void AHookCardActor::StartRestock(FVector DeckPosition,float Delay)
{
    RevealFrom=DeckPosition;RevealTo=GetActorLocation();
    RevealFromSize=FVector2D(240.585f,343.693f);RevealToSize=CurrentSize;
    RevealElapsed=-Delay;bRevealRunning=true;bRestockMotion=true;bInitialized=true;
    RevealCompleted.Unbind();
}

void AHookCardActor::StartReveal(FVector From,FVector To,FVector2D FromSize,FVector2D ToSize,FSimpleDelegate Completed)
{
    RevealFrom=From;RevealTo=To;RevealFromSize=FromSize;RevealToSize=ToSize;
    bRestockMotion=false;RevealElapsed=0;bRevealRunning=true;bInitialized=true;RevealCompleted=Completed;
    Back->SetRelativeRotation(FQuat(FVector::RightVector,PI));
    const auto P=FHookRevealMotion::Sample(0,From,To,FromSize,ToSize);
    SetActorLocationAndRotation(P.Position,P.Rotation);CurrentSize=P.Size;
    Front->SetRelativeScale3D(FVector(CurrentSize.X/100,CurrentSize.Y/100,1));
    Back->SetRelativeScale3D(FVector(CurrentSize.X/100,CurrentSize.Y/100,1));
}

void AHookCardActor::StartDiscard(FVector To,float Delay)
{
    DiscardFrom=GetActorLocation();DiscardRotation=GetActorQuat();DiscardSize=CurrentSize;
    GoalPosition=To;GoalRotation=FRotator(0,90,0).Quaternion();GoalSize=FHookTableLayout::ActionDiscardSize(); // solo descartes de acciones
    DiscardElapsed=-Delay;bDiscardRunning=true;bDealRunning=false;bPlayed=true;
    SetActorHiddenInGame(false);SetActorEnableCollision(false);
}
