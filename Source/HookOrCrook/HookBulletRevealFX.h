#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HookBulletRevealFX.generated.h"
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UTexture2D;
class UMaterialInterface;
// Animación de revelado en la mesa para cada bala salvo @#$%! (que tiene AHookIllustratedBulletFX).
// La carta cobra vida encima de la física, un aro de luz se expande y unas chispas se mueven según la bala.
// No retiene el turno: el juego sigue mientras se ve (16/12/2026).
UCLASS()
class HOOKORCROOK_API AHookBulletRevealFX : public AActor
{
    GENERATED_BODY()
public:
    AHookBulletRevealFX();
    virtual void Tick(float DeltaSeconds) override;
    void Setup(int32 InType);
    static constexpr float Duration=1.3f;
    static FLinearColor TintFor(int32 Type);
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Illustration;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Wave;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ArtMID;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WaveMID;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SparkMID;
    UPROPERTY() TObjectPtr<UPointLightComponent> Light;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Fragments;
    UPROPERTY() TObjectPtr<UMaterialInterface> DarkMaterial;
    int32 Type=0;
    float Age=0;
    void Pose(int32 I,float T,float Fade);
};
