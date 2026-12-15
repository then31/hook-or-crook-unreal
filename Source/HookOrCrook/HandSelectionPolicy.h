#pragma once
#include "LocalDuelState.h"

// Validate the complete UI selection before invoking the existing rule decisions.
struct FHookHandSelectionPolicy
{
    static bool Active(const FHookLocalDuel& D,int32 P)
    {
        return D.Alive(P)&&D.DecisionPlayer()==P&&
            (D.Phase==EHookDuelPhase::DiscardChoice||(D.Phase==EHookDuelPhase::ActionChoice&&
            (D.Choice==FHookLocalDuel::EChoice::WindDiscard||D.Choice==FHookLocalDuel::EChoice::GunsDiscard)));
    }
    static int32 Maximum(const FHookLocalDuel& D,int32 P)
    {return !Active(D,P)?0:D.Phase==EHookDuelPhase::DiscardChoice?1:FMath::Min(D.ChoiceRemaining,D.ChoiceOptions.Num());}
    static bool Optional(const FHookLocalDuel& D)
    {return D.Phase==EHookDuelPhase::ActionChoice&&D.Choice==FHookLocalDuel::EChoice::GunsDiscard;}
    static bool Allowed(const FHookLocalDuel& D,int32 P,int32 Id)
    {return Active(D,P)&&D.Hands[P].Contains(Id)&&(D.Phase==EHookDuelPhase::DiscardChoice||D.ChoiceOptions.Contains(Id));}
    static bool CanConfirm(const FHookLocalDuel& D,int32 P,const TArray<int32>& Cards)
    {
        if(!Active(D,P)||Cards.Num()>Maximum(D,P)||(!Optional(D)&&Cards.Num()!=Maximum(D,P)))return false;
        TSet<int32> Unique;
        for(int32 Id:Cards){if(!Allowed(D,P,Id)||Unique.Contains(Id))return false;Unique.Add(Id);}
        return true;
    }
    static bool Commit(FHookLocalDuel& D,int32 P,const TArray<int32>& Cards)
    {
        if(!CanConfirm(D,P,Cards))return false;
        if(D.Phase==EHookDuelPhase::DiscardChoice)return D.Play(P,Cards[0]);
        const auto Kind=D.Choice;
        for(int32 Id:Cards)if(!D.ChooseAction(P,Id))return false;
        // Optional Guns Down finishes only this player's choice, never the next player's.
        if(Kind==FHookLocalDuel::EChoice::GunsDiscard&&D.Phase==EHookDuelPhase::ActionChoice&&D.Choice==Kind&&D.ChoiceActor==P)
            return D.ChooseAction(P,INDEX_NONE);
        return true;
    }
};
