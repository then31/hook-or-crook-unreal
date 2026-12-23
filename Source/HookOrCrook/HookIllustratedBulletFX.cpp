#include "HookIllustratedBulletFX.h"
#include "HookAudio.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
AHookIllustratedBulletFX::AHookIllustratedBulletFX()
{
    PrimaryActorTick.bCanEverTick=true;SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("ExplosionRoot")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane")),Cube(TEXT("/Engine/BasicShapes/Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Art(TEXT("/Game/HookOrCrook/Materials/IllustratedBullets/M_ExplosionArt")),Ring(TEXT("/Game/HookOrCrook/Materials/IllustratedBullets/M_ExplosionWave")),Spark(TEXT("/Game/HookOrCrook/Materials/M_RevealSpark")),Dark(TEXT("/Game/HookOrCrook/Materials/M_Backdrop"));
    Illustration=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LivingIllustration"));Illustration->SetupAttachment(RootComponent);Illustration->SetStaticMesh(Plane.Object);Illustration->SetMaterial(0,Art.Object);Illustration->SetRelativeScale3D(FVector(4.10,5.92635,1));Illustration->SetRelativeLocation(FVector(0,0,3));Illustration->SetCollisionEnabled(ECollisionEnabled::NoCollision);Illustration->SetCastShadow(false);Illustration->TranslucencySortPriority=10;
    Wave=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PressureWave"));Wave->SetupAttachment(RootComponent);Wave->SetStaticMesh(Plane.Object);Wave->SetMaterial(0,Ring.Object);Wave->SetRelativeLocation(FVector(0,0,2));Wave->SetCollisionEnabled(ECollisionEnabled::NoCollision);Wave->SetCastShadow(false);Wave->TranslucencySortPriority=9;
    Light=CreateDefaultSubobject<UPointLightComponent>(TEXT("FlashLight"));Light->SetupAttachment(RootComponent);Light->SetRelativeLocation(FVector(0,0,170));Light->SetLightColor(FLinearColor(1,.24f,.035f));Light->SetAttenuationRadius(850);Light->SetCastShadows(false);Light->SetIntensity(0);
    static ConstructorHelpers::FObjectFinder<USoundWave> ExplosionSound(TEXT("/Game/HookOrCrook/Audio/S_ExplosionReveal"));
    ExplosionAudio=CreateDefaultSubobject<UAudioComponent>(TEXT("ExplosionAudio"));
    ExplosionAudio->SetupAttachment(RootComponent);
    ExplosionAudio->bAutoActivate=false;
    ExplosionAudio->bAllowSpatialization=false;
    ExplosionAudio->bStopWhenOwnerDestroyed=true;
    ExplosionAudio->SetSound(ExplosionSound.Object);
    for(int32 I=0;I<24;++I)
    {
        auto C=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Fragment_%02d"),I));C->SetupAttachment(RootComponent);C->SetStaticMesh(Cube.Object);C->SetMaterial(0,I%3==0?Spark.Object:Dark.Object);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->SetVisibility(false);Fragments.Add(C);
    }
}
void AHookIllustratedBulletFX::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);Age+=DeltaSeconds;
    if(!bSoundPlayed&&Age>=.18f)
    {
        bSoundPlayed=true;
        ExplosionAudio->SetVolumeMultiplier(FHookAudio::Effects);
        if(FHookAudio::Effects>0)ExplosionAudio->Play();
#if WITH_DEV_AUTOMATION_TESTS
        UE_LOG(LogTemp,Display,TEXT("HOC_EXPLOSION_AUDIO started=%d age=%.3f"),ExplosionAudio->IsPlaying(),Age);
#endif
    }
    if(!ArtMID){ArtMID=Illustration->CreateDynamicMaterialInstance(0);WaveMID=Wave->CreateDynamicMaterialInstance(0);}
    if(ArtMID)ArtMID->SetScalarParameterValue(TEXT("Age"),Age);
    if(WaveMID)WaveMID->SetScalarParameterValue(TEXT("Age"),Age);
    const float T=FMath::Clamp((Age-.18f)/1.1f,0.f,1.f),Fade=FMath::Clamp((Duration-Age)/.35f,0.f,1.f);
    const float Expand=1-FMath::Pow(1-T,3.f);
    Wave->SetRelativeScale3D(FVector((260+560*Expand)/100,(260+560*Expand)/100,1));
    const float Kick=FMath::Exp(-FMath::Square((Age-.27f)/.10f));Light->SetIntensity(18000*Kick);
    for(int32 I=0;I<Fragments.Num();++I)
    {
        const float A=I*2*PI/Fragments.Num()+.12f*FMath::Sin(I*3.f);const FVector D(FMath::Cos(A),FMath::Sin(A),0);
        const float Radius=70+(180+(I%5)*29)*Expand;
        Fragments[I]->SetRelativeLocation(D*Radius+FVector(0,0,16+70*FMath::Sin(T*PI)));
        Fragments[I]->SetRelativeRotation(FRotator(T*180,I*37+T*230,T*170));
        Fragments[I]->SetRelativeScale3D(FVector((7+I%5*3)*Fade/100,(3+I%3*3)*Fade/100,.025f*Fade));
        Fragments[I]->SetVisibility(Age>.18f&&Fade>0);
    }
    if(Age>=Duration)Destroy();
}
