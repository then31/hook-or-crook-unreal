#pragma once
#include "CoreMinimal.h"

// Shared bullet deck. Physical card IDs preserve the five Eat Lead copies.
struct FHookBulletDeckState
{
    TArray<int32> DrawPile,Discard,Removed;
    int32 Current=INDEX_NONE;
    bool bRevealing=false,bRestocking=false;
    FRandomStream Random;
    explicit FHookBulletDeckState(int32 Seed=1):Random(Seed)
    {for(int32 I=0;I<14;++I)DrawPile.Add(I);Shuffle();}
    static int32 TypeOf(int32 Id){return Id<5?0:Id-4;}
    void Shuffle(){for(int32 I=DrawPile.Num()-1;I>0;--I)DrawPile.Swap(I,Random.RandRange(0,I));}
    bool Reveal()
    {
        if(bRevealing||bRestocking||DrawPile.IsEmpty())return false;
        Current=DrawPile.Pop();bRevealing=true;return true;
    }
    bool RetireCurrent()
    {
        if(bRevealing||bRestocking||Current!=6||!Discard.Contains(Current))return false;
        Discard.RemoveSingle(Current);Removed.Add(Current);return true;
    }
    bool BeginRestock()
    {
        if(bRevealing||bRestocking||!DrawPile.IsEmpty()||Discard.IsEmpty())return false;
        bRestocking=true;return true;
    }
    void FinishRestock()
    {
        if(!bRestocking)return;
        DrawPile=MoveTemp(Discard);Discard.Reset();Shuffle();Current=INDEX_NONE;bRestocking=false;
    }
    void Finish()
    {
        if(!bRevealing)return;
        Discard.Add(Current);bRevealing=false;
    }
};
