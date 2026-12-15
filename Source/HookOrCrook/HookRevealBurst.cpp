#include "HookRevealBurst.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
AHookRevealBurst::AHookRevealBurst()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("BurstRoot")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Game/HookOrCrook/Materials/M_RevealSpark"));
    for(int32 I=0;I<30;++I)
    {
        auto Ray=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Spark_%02d"),I));
        Ray->SetupAttachment(RootComponent);Ray->SetStaticMesh(Mesh.Object);Ray->SetMaterial(0,Material.Object);
        Ray->SetCollisionEnabled(ECollisionEnabled::NoCollision);Ray->SetCastShadow(false);
        Rays.Add(Ray);
    }
    SetProgress(0);
}
void AHookRevealBurst::SetProgress(float Progress)
{
    const float T=FMath::Clamp(Progress,0.f,1.f);

    for(int32 I=0;I<Rays.Num();++I)
    {
        const float Local=FMath::Clamp((T-(I%3)*.055f)/.89f,0.f,1.f);
        const float Envelope=FMath::Sin(PI*FMath::Pow(Local,.65f));
        const float Angle=I*2*PI/Rays.Num()+.14f*FMath::Sin(float(I)*7);
        const FVector D(FMath::Cos(Angle),FMath::Sin(Angle),0);
        const float Radius=65+(180+45*(I%3))*(1-FMath::Pow(1-Local,2.f));
        Rays[I]->SetRelativeLocation(D*Radius+FVector(0,0,(25+I%4*12)*FMath::Sin(PI*Local)));
        Rays[I]->SetRelativeRotation(FRotator(0,FMath::RadiansToDegrees(Angle),0));
        Rays[I]->SetRelativeScale3D(FVector((20+8*(I%3))*Envelope/100,3.5f*Envelope/100,.025));
        Rays[I]->SetVisibility(Local>0&&Local<1);
    }
}
void AHookRevealBurst::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);Age+=DeltaSeconds;
    SetProgress(Age/.9f);
    if(Age>=.9f)Destroy();
}
