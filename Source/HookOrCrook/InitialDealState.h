#pragma once
#include "CoreMinimal.h"
struct FHookInitialDealState
{
    static constexpr float Stagger=.13f,Flight=.55f;
    TArray<int32> DrawPile,Discard;
    FRandomStream RecycleRandom{42};
    int32 HandBase=0;
    int32 HandSize=5,Dealt=0;
    float Elapsed=0;
    bool bStarted=false,bDealing=false,bRestocking=false;
    FHookInitialDealState(int32 Players=2,int32 Seed=1)
    {
        Players=FMath::Clamp(Players,2,10);HandSize=Players<=5?5:4;
        const int32 PaybackCopies=Players<=4?4:(Players<=7?3:2);
        for(int32 Type=0;Type<17;++Type)
            for(int32 Copy=0;Copy<(Type==7?PaybackCopies:4);++Copy)DrawPile.Add(Type*4+Copy);
        FRandomStream Random(Seed);
        for(int32 I=DrawPile.Num()-1;I>0;--I)DrawPile.Swap(I,Random.RandRange(0,I));
    }
    bool Begin(){if(bStarted||bRestocking||DrawPile.Num()<HandSize)return false;bStarted=bDealing=true;return true;}
    bool BeginBatch(int32 Count,int32 Existing)
    {
        if(bDealing||bRestocking||Count<=0||DrawPile.IsEmpty())return false;
        HandBase=Existing;HandSize=FMath::Min(Count,DrawPile.Num());Dealt=0;Elapsed=0;
        bStarted=bDealing=true;return true;
    }
    bool CanRestock() const {return !bDealing&&!bRestocking&&DrawPile.IsEmpty()&&!Discard.IsEmpty();}
    bool BeginRestock(){if(!CanRestock())return false;bRestocking=true;return true;}
    bool FinishRestock()
    {
        if(!bRestocking)return false;
        DrawPile=MoveTemp(Discard);Discard.Reset();
        for(int32 I=DrawPile.Num()-1;I>0;--I)DrawPile.Swap(I,RecycleRandom.RandRange(0,I));
        bRestocking=false;return true;
    }
    void Advance(float Delta,TArray<int32>& Hand)
    {
        if(!bDealing||!FMath::IsFinite(Delta)||Delta<0)return;
        Elapsed+=Delta;
        while(Dealt<HandSize&&Elapsed>=Dealt*Stagger){
            Hand.Add(DrawPile.Pop());++Dealt;
        }
        if(Dealt==HandSize&&Elapsed>=(HandSize-1)*Stagger+Flight+.1f)bDealing=false;
    }
};
