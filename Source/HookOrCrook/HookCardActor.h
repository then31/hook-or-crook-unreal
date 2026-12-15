#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HookCardActor.generated.h"
class UStaticMeshComponent;
class UMaterialInterface;
UCLASS()
class HOOKORCROOK_API AHookCardActor : public AActor
{
    GENERATED_BODY()
public:
    AHookCardActor();
    virtual void Tick(float DeltaSeconds) override;
    void SetAppearance(UMaterialInterface* FaceMaterial,UMaterialInterface* BackMaterial,UMaterialInterface* EdgeMaterial);
    void SetPose(FVector Position,FQuat Rotation,FVector2D Size,bool Selected);
    void StartReveal(FVector From,FVector To,FVector2D FromSize,FVector2D ToSize,FSimpleDelegate Completed);
    void StartRestock(FVector DeckPosition,float Delay);
    void StartShuffle(int32 Index,int32 Count);
    void StartDeal(FVector From);
    void StartDiscard(FVector To,float Delay);
    bool bDiscardRunning=false;
    float DiscardElapsed=0;
    FVector DiscardFrom;
    FQuat DiscardRotation;
    FVector2D DiscardSize;
    bool IsDealing() const {return bDealRunning;}
    int32 CardId=INDEX_NONE;
    bool bPlayed=false;
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Shadow;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Front;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Back;
    FVector GoalPosition=FVector::ZeroVector;
    FQuat GoalRotation=FQuat::Identity;
    FVector2D GoalSize=FVector2D(100,140),CurrentSize=FVector2D(100,140);
    bool bInitialized=false,bRevealRunning=false,bRestockMotion=false,bShuffleRunning=false;
    int32 ShuffleIndex=0,ShuffleCount=1;
    bool bDealRunning=false;
    float DealElapsed=0;
    FVector DealFrom;
    float ShuffleElapsed=0;
    FVector ShuffleOrigin;
    float RevealElapsed=0;
    FVector RevealFrom,RevealTo;
    FVector2D RevealFromSize,RevealToSize;
    FSimpleDelegate RevealCompleted;
};
