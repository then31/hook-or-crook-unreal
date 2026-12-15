#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DiceState.h"
#include "HookDiceActor.generated.h"
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FHookDieRolled,int32,Face,bool,bSuccess);

UCLASS()
class HOOKORCROOK_API AHookDiceActor : public AActor
{
    GENERATED_BODY()
public:
    AHookDiceActor();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    UFUNCTION(BlueprintCallable) bool Roll();
    bool RollTo(int32 Face);
    UPROPERTY(BlueprintAssignable) FHookDieRolled OnRolled;
    bool IsRolling() const {return State.bRolling;}
    int32 GetLastFace() const {return State.LastFace;}
    int32 GetCompletedRolls() const {return State.CompletedRolls;}
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Faces;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> FaceMaterials;
    FHookDiceState State;
    FRandomStream Random;
    FQuat StartRotation,TargetRotation;
    FVector RestPosition;
    void UpdateFaceLighting();
};
