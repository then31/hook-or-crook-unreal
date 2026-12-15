#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HookRevealBurst.generated.h"
class UStaticMeshComponent;
UCLASS()
class HOOKORCROOK_API AHookRevealBurst : public AActor
{
    GENERATED_BODY()
public:
    AHookRevealBurst();
    virtual void Tick(float DeltaSeconds) override;
    UFUNCTION(BlueprintCallable) void SetProgress(float Progress);
private:
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Rays;
    float Age=0;
};
