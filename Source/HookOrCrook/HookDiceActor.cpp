#include "HookDiceActor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Misc/Guid.h"

AHookDiceActor::AHookDiceActor()
{
    PrimaryActorTick.bCanEverTick=true;
    auto Root=CreateDefaultSubobject<USceneComponent>(TEXT("DiceRoot"));SetRootComponent(Root);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane"));
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DieBody"));Body->SetupAttachment(Root);
    Body->SetStaticMesh(Cube.Object);Body->SetRelativeScale3D(FVector(1.10));
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    for(int32 I=0;I<6;++I)
    {
        auto Face=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Face%d"),I));
        Face->SetupAttachment(Root);Face->SetStaticMesh(Plane.Object);
        Face->SetRelativeLocation(FHookDiceState::Normal(I)*55.1f);
        Face->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::UpVector,FHookDiceState::Normal(I)));
        Face->SetRelativeScale3D(FVector(1.075f,1.075f,1));
        Face->SetCollisionEnabled(ECollisionEnabled::NoCollision);Faces.Add(Face);
    }
}
void AHookDiceActor::BeginPlay()
{
    Super::BeginPlay();RestPosition=GetActorLocation();Random.Initialize(GetTypeHash(FGuid::NewGuid()));
    auto Mark=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/HookOrCrook/Materials/Dice/M_DieMarked"));
    auto Empty=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/HookOrCrook/Materials/Dice/M_DieEmpty"));
    auto Edge=UMaterialInstanceDynamic::Create(Empty,this);
    Edge->SetScalarParameterValue(TEXT("Shade"),1.25f);Body->SetMaterial(0,Edge);
    for(int32 I=0;I<6;++I)
    {
        auto Material=UMaterialInstanceDynamic::Create(FHookDiceState::IsMarked(I)?Mark:Empty,this);
        Faces[I]->SetMaterial(0,Material);FaceMaterials.Add(Material);
    }
    SetActorRotation(FHookDiceState::Landing(0));UpdateFaceLighting();
}
bool AHookDiceActor::Roll(){return RollTo(Random.RandRange(0,5));}
bool AHookDiceActor::RollTo(int32 Face)
{
    if(State.bRolling)return false;
    // Uniform d6: exactly two marked faces; 1/3 success. One draw only.
    if(!State.Begin(Face))return false;
    StartRotation=GetActorQuat();TargetRotation=FHookDiceState::Landing(State.PendingFace);
    UE_LOG(LogTemp,Display,TEXT("HOC_DIE_STARTED roll=%d"),State.CompletedRolls+1);return true;
}
void AHookDiceActor::Tick(float Delta)
{
    Super::Tick(Delta);
    if(!State.bRolling)return;
    const bool Completed=State.Advance(Delta);
    const float T=FMath::Clamp(State.Elapsed/FHookDiceState::Duration,0.f,1.f);
    const float Ease=1.f-FMath::Pow(1.f-T,3.f);
    const FQuat Spin=FRotator(720.f*Ease,360.f*Ease,720.f*Ease).Quaternion();
    SetActorRotation(Spin*FQuat::Slerp(StartRotation,TargetRotation,Ease));
    SetActorLocation(RestPosition+FVector(35.f*FMath::Sin(T*PI),18.f*FMath::Sin(T*2*PI),125.f*FMath::Abs(FMath::Sin(T*3*PI))*FMath::Square(1.f-T)));
    if(Completed)
    {
        SetActorLocationAndRotation(RestPosition,TargetRotation);
        UE_LOG(LogTemp,Display,TEXT("HOC_DIE_RESULT roll=%d face=%d marked=%d"),State.CompletedRolls,State.LastFace,FHookDiceState::IsMarked(State.LastFace));
        OnRolled.Broadcast(State.LastFace,FHookDiceState::IsMarked(State.LastFace));
    }
    UpdateFaceLighting();
}
void AHookDiceActor::UpdateFaceLighting()
{
    const FVector Light=FVector(.5,-.3,1).GetSafeNormal();
    for(int32 I=0;I<FaceMaterials.Num();++I)
        if(FaceMaterials[I])FaceMaterials[I]->SetScalarParameterValue(TEXT("Shade"),.88f+.30f*FMath::Max(0.f,FVector::DotProduct(GetActorQuat().RotateVector(FHookDiceState::Normal(I)),Light)));
}
