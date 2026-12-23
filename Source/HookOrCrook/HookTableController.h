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
    void LandActionDiscard(int32 Id); // la interfaz ya la trajo volando: aparece quieta en la pila
    void SetActionDeckVisible(bool Visible);
    TArray<int32> ActionDiscardIds;
    void ResetPhysicalCards();
    void ResetMatchPresentation();
    int32 CurrentBulletType() const {return FHookBulletDeckState::TypeOf(BulletDeck.Current);}
    // @#$%!: la ilustración viva con su onda, sus fragmentos y su sonido, sobre la bala revelada. Retiene el turno mientras dura.
    void StartBlast();
    // La carta 3D sigue en el aire (IsBulletRevealing también cuenta la explosión).
    bool IsBulletFlying() const {return BulletDeck.bRevealing;}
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
    // La escena de revelación dibuja la carta en Slate (sale del tambor, crece y baja a la pila): mientras tanto la
    // carta 3D y su animación de mesa se ocultan para no verse dos veces.
    void SetRevealOverlay(bool bOn);
    // Acerca la cámara cenital a la mesa (1 = vista normal). Lo usa el duelo (DuelViewUi.inl).
    void SetTableZoom(float Zoom);
    // De dónde sale la carta que un rival descarta: su lado de la mesa o, en un duelo, la fila de cartas jugadas.
    FVector RemoteDiscardFrom=FVector(726,0,180);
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
    bool DieSucceeded() const;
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
    bool bRevealOverlay=false;
    float TableOrthoWidth=0;
    UPROPERTY() TObjectPtr<AHookTableSignals> TableSignals;
    FHookBulletDeckState BulletDeck;
    UPROPERTY() TObjectPtr<AActor> BulletDeckVisual;
    UPROPERTY() TObjectPtr<AActor> ActionDeckVisual;
    FTimerHandle RestockTimer,ShuffleTimer;
    bool bBulletShuffling=false,bHasPlayedAction=false;
    double BulletRevealStarted=-100;
    TSharedPtr<SWidget> TableUI;
    TFunction<void()> StopTableMusic; // la música vive en la interfaz y se para con ella
};

UCLASS()
class HOOKORCROOK_API AHookTableGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AHookTableGameMode();
};





