#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HookTableSignals.generated.h"
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
UCLASS()
class HOOKORCROOK_API AHookTableSignals : public AActor
{
    GENERATED_BODY()
public:
    AHookTableSignals();
    virtual void Tick(float DeltaSeconds) override;
    UFUNCTION(BlueprintCallable) void UpdatePresentation(FVector TokenPosition,FVector From,FVector To,float ArrowAge);
private:
    UPROPERTY() TObjectPtr<USceneComponent> TokenRoot;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Links;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Tip;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Pulse;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ArrowMaterial;
    FVector TokenGoal=FVector::ZeroVector;
    bool bPlaced=false;
};
