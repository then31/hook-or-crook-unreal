#pragma once
#include "CoreMinimal.h"

// Local interaction rehearsal. Deliberately separate from future authoritative rules.
struct FHookInteractionState
{
    TArray<int32> Hand {0, 1, 2, 3};
    int32 SelectedCard = INDEX_NONE;
    int32 Target = INDEX_NONE;
    int32 LastPlayed = INDEX_NONE;
    int32 LastTarget = INDEX_NONE;
    int32 PlayedCount = 0;
    int32 NextCardId = 4;
    int32 AddPreviewCard() { const int32 Id=NextCardId++; Hand.Add(Id); return Id; }
    bool SelectCard(int32 Id)
    {
        if (!Hand.Contains(Id)) return false;
        SelectedCard = SelectedCard == Id ? INDEX_NONE : Id;
        Target = INDEX_NONE;
        return true;
    }
    bool SelectTarget(int32 Seat)
    {
        if (!Hand.Contains(SelectedCard) || Seat < 1 || Seat > 5) return false;
        Target = Seat;
        return true;
    }
    bool CanPlay() const { return Hand.Contains(SelectedCard) && Target >= 1 && Target <= 5; }
    bool Play()
    {
        if (!CanPlay()) return false;
        LastPlayed = SelectedCard;
        LastTarget = Target;
        Hand.RemoveSingle(SelectedCard);
        ++PlayedCount;
        SelectedCard = Target = INDEX_NONE;
        return true;
    }
    void Cancel() { SelectedCard = Target = INDEX_NONE; }
};

