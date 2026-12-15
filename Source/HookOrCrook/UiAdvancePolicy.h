#pragma once
#include "LocalDuelState.h"
// Presentation policy: never delegates a human decision to the bot policy.
struct FHookUiAdvancePolicy
{
    static bool CanAdvance(const FHookLocalDuel& D,int32 Player,bool Manual)
    {
        if(Manual||D.DecisionPlayer()!=Player||!D.Alive(Player))return false;
        switch(D.Phase)
        {
        case EHookDuelPhase::Response:case EHookDuelPhase::RevealResponse:
        case EHookDuelPhase::Retaliation:case EHookDuelPhase::GlobalResponse:
        case EHookDuelPhase::AwaitDefense:break;
        default:return false;
        }
        for(int32 Id:D.Hands[Player])if(D.CardReason(Player,Id).IsEmpty())return false;
        return true;
    }
};
