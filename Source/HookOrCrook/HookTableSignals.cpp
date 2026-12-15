#include "HookTableSignals.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Math/RotationMatrix.h"
AHookTableSignals::AHookTableSignals()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SignalsRoot")));
    TokenRoot=CreateDefaultSubobject<USceneComponent>(TEXT("TurnTokenRoot"));TokenRoot->SetupAttachment(RootComponent);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Gold(TEXT("/Game/HookOrCrook/Materials/M_SignalGold"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Brass(TEXT("/Game/HookOrCrook/Materials/M_Brass"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Dark(TEXT("/Game/HookOrCrook/Materials/M_Backdrop"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Face(TEXT("/Game/HookOrCrook/Materials/Tokens/M_TurnTokenFace"));
    auto Setup=[&](UStaticMeshComponent* C,USceneComponent* Parent,UStaticMesh* Mesh,UMaterialInterface* Mat)
    {C->SetupAttachment(Parent);C->SetStaticMesh(Mesh);C->SetMaterial(0,Mat);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);};
    auto Edge=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TokenBrassEdge"));Setup(Edge,TokenRoot,Cylinder.Object,Brass.Object);Edge->SetRelativeScale3D(FVector(1.58,1.58,.14));
    auto Inset=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TokenDarkInset"));Setup(Inset,TokenRoot,Cylinder.Object,Dark.Object);Inset->SetRelativeScale3D(FVector(1.43,1.43,.03));Inset->SetRelativeLocation(FVector(0,0,8));
    auto Print=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OriginalTurnArtwork"));Setup(Print,TokenRoot,Plane.Object,Face.Object);Print->SetRelativeScale3D(FVector(.78,1.17,1));Print->SetRelativeLocation(FVector(0,0,10));
    for(int32 I=0;I<32;++I)
    {auto C=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("ArrowLink_%02d"),I));Setup(C,RootComponent,Cylinder.Object,Gold.Object);C->SetCastShadow(false);Links.Add(C);}
    Tip=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RaisedArrowTip"));Setup(Tip,RootComponent,Cone.Object,Gold.Object);Tip->SetCastShadow(false);
    Pulse=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TravellingPulse"));Setup(Pulse,RootComponent,Sphere.Object,Gold.Object);Pulse->SetCastShadow(false);
}
void AHookTableSignals::UpdatePresentation(FVector TokenPosition,FVector From,FVector To,float ArrowAge)
{
    TokenGoal=TokenPosition;
    if(!bPlaced){TokenRoot->SetWorldLocation(TokenGoal);TokenRoot->SetWorldRotation(FRotator(0,90,0));bPlaced=true;}
    const bool Show=ArrowAge>=0&&ArrowAge<2.2f&&FVector::DistSquared(From,To)>1;
    for(auto C:Links)C->SetVisibility(Show);Tip->SetVisibility(Show);Pulse->SetVisibility(Show);
    if(!Show)return;
    if(!ArrowMaterial){ArrowMaterial=Links[0]->CreateDynamicMaterialInstance(0);for(auto C:Links)C->SetMaterial(0,ArrowMaterial);Tip->SetMaterial(0,ArrowMaterial);Pulse->SetMaterial(0,ArrowMaterial);}
    ArrowMaterial->SetScalarParameterValue(TEXT("Opacity"),FMath::Clamp((2.2f-ArrowAge)/.55f,0.f,1.f));
    const FVector Delta=To-From;
    FVector Bend=FVector(-Delta.Y,Delta.X,0).GetSafeNormal();
    if(Bend.X>0)Bend=-Bend;
    const FVector Mid=(From+To)*.5f+Bend*420.f+FVector(0,0,250);
    auto Point=[&](float T){return From*FMath::Square(1-T)+Mid*(2*T*(1-T))+To*(T*T);};
    // Grow from attacker to target before sending the pulse along the curved tube.
    const float Grow=FMath::Clamp(ArrowAge/.3f,0.f,1.f);
    for(int32 I=0;I<Links.Num();++I)
    {
        const FVector A=Point(Grow*I/Links.Num()),B=Point(Grow*(I+1)/Links.Num()),D=B-A;
        Links[I]->SetWorldLocation((A+B)*.5f);Links[I]->SetWorldRotation(FRotationMatrix::MakeFromZ(D).Rotator());
        Links[I]->SetWorldScale3D(FVector(.10,.10,FMath::Max(.01,(D.Size()+1)/100)));
    }
    const FVector End=Point(Grow),Dir=(End-Point(FMath::Max(0.f,Grow-.02f))).GetSafeNormal();
    Tip->SetWorldLocation(End-Dir*21);Tip->SetWorldRotation(FRotationMatrix::MakeFromZ(Dir).Rotator());Tip->SetWorldScale3D(FVector(.45,.45,.60));
    Pulse->SetWorldLocation(Point(FMath::Fmod(ArrowAge*1.1f,1.f)*Grow));Pulse->SetWorldScale3D(FVector(.21));
}
void AHookTableSignals::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);if(IsHidden()||!bPlaced)return;
    TokenRoot->SetWorldLocation(FMath::VInterpTo(TokenRoot->GetComponentLocation(),TokenGoal,DeltaSeconds,8.f));
    const float Lean=FMath::Clamp((TokenGoal-TokenRoot->GetComponentLocation()).Size()*.025f,0.f,12.f);
    TokenRoot->SetWorldRotation(FRotator(Lean,90,0));
}

