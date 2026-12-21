#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameModeBase.h"
#include "BulletDeckState.h"
#include "HookTableController.generated.h"

class AHookRevealBurst;
class AHookIllustratedBulletFX;
class AHookBulletRevealFX;
class AHookTableSignals;

class UTexture2D;
class SWidget;
class AHookCardActor;
class UMaterialInterface;
class AHookDiceActor;

UCLASS()
class HOOKORCROOK_API AHookTableController : public APlayerController
{
    GENERATED_BODY()
public:

    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> MenuTextures;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> CardTextures;
    void BeginHandLayout();
    void UpdateTableSignals(FVector2D Token,FVector2D From,FVector2D To,float ArrowAge);
    void HideTableSignals();
    void DisplayPhysicalCard(int32 Id,FVector2D AbsoluteCenter,FVector2D AbsoluteSize,float Angle,bool Raised,bool Selected,int32 Order,bool FaceDown=false,bool Playable=false,bool Dimmed=false);
    int32 PickPhysicalCard(FVector2D AbsolutePosition) const;
    void PlayPhysicalCard(int32 Id);
    void DiscardActionHand(const TArray<int32>& Ids);
    void StartActionRestock();
    void ShuffleActions();
    void FinishActionRestock();
    void ReconcileActionDiscard(const TArray<int32>& Ids);
    void SetActionDeckVisible(bool Visible);
    TArray<int32> ActionDiscardIds;
    void ResetPhysicalCards();
    void ResetMatchPresentation();
    int32 CurrentBulletType() const {return FHookBulletDeckState::TypeOf(BulletDeck.Current);}
    void RetireCurrentBullet();
    FHookBulletDeckState& GetBulletRulesState(){return BulletDeck;}
    void RefreshBulletRulesPresentation();
    bool ShowRuleDie(int32 Face);
    void RemovePhysicalCard(int32 Id);
    bool HasPlayedAction() const {return bHasPlayedAction;}
    const TArray<int32>& GetBulletDiscard() const {return BulletDeck.Discard;}
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> BotPortraitTextures;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> OpponentTextures;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> InspectActionTextures;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> InspectBulletTextures;
    bool RevealBullet();
    bool RestockBullets();
    bool IsBulletRestocking() const {return BulletDeck.bRestocking;}
    bool CanRestockBullets() const {return !IsBulletRevealing()&&!BulletDeck.bRestocking&&BulletDeck.DrawPile.IsEmpty();}
    int32 RemainingBullets() const {return BulletDeck.DrawPile.Num();}
    bool IsBulletRevealing() const;
    FString BulletStatus() const;
    float BulletRevealAge() const;
    UPROPERTY() TObjectPtr<AHookCardActor> RevealedBullet;
    UPROPERTY() TArray<TObjectPtr<AHookCardActor>> BulletDiscardActors;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> BulletMaterials;
    UPROPERTY() TObjectPtr<UMaterialInterface> BulletBack;
    bool RollDie();
    bool IsDieRolling() const;
    bool HasDieResult() const;
    FString DieStatus() const;
    UPROPERTY() TObjectPtr<AHookDiceActor> Dice;
    UPROPERTY() TMap<int32,TObjectPtr<AHookCardActor>> PhysicalCards;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> FaceMaterials;
    UPROPERTY() TObjectPtr<UMaterialInterface> BackMaterial;
    UPROPERTY() TObjectPtr<UMaterialInterface> EdgeMaterial;
    UPROPERTY() TObjectPtr<UMaterialInterface> SelectedEdgeMaterial;
private:

    UPROPERTY() TObjectPtr<AHookRevealBurst> ActiveRevealFX;
    UPROPERTY() TObjectPtr<AHookIllustratedBulletFX> ActiveIllustration;
    UPROPERTY() TObjectPtr<AHookBulletRevealFX> ActiveBulletFX;
    UPROPERTY() TObjectPtr<AHookTableSignals> TableSignals;
    FHookBulletDeckState BulletDeck;
    UPROPERTY() TObjectPtr<AActor> BulletDeckVisual;
    UPROPERTY() TObjectPtr<AActor> ActionDeckVisual;
    FTimerHandle RestockTimer,ShuffleTimer;
    bool bBulletShuffling=false,bHasPlayedAction=false;
    double BulletRevealStarted=-100;
    TSharedPtr<SWidget> TableUI;
};

UCLASS()
class HOOKORCROOK_API AHookTableGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AHookTableGameMode();
};





