#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HookIllustratedBulletFX.generated.h"
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UAudioComponent;
UCLASS()
class HOOKORCROOK_API AHookIllustratedBulletFX : public AActor
{
    GENERATED_BODY()
public:
    AHookIllustratedBulletFX();
    virtual void Tick(float DeltaSeconds) override;
    static constexpr float Duration=1.45f;
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Illustration;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Wave;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ArtMID;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WaveMID;
    UPROPERTY() TObjectPtr<UPointLightComponent> Light;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Fragments;
    UPROPERTY() TObjectPtr<UAudioComponent> ExplosionAudio;
    bool bSoundPlayed=false;
    float Age=0;
};
