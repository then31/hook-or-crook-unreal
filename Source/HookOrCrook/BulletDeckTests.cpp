#include "BulletDeckState.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookBulletDeckTest,"HookOrCrook.Bullets.RevealAndRecycle",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookBulletDeckTest::RunTest(const FString&)
{
    FHookBulletDeckState Deck(42);TSet<int32> FirstCycle;TArray<int32> Types;Types.Init(0,10);
    TestEqual(TEXT("Fourteen physical bullets"),Deck.DrawPile.Num(),14);
    for(int32 I=0;I<70;++I)
    {
        if(Deck.DrawPile.IsEmpty())
        {
            const int32 Last=Deck.Current;
            TestFalse(TEXT("Empty deck cannot auto-recycle"),Deck.Reveal());
            TestEqual(TEXT("Last bullet remains displayed"),Deck.Current,Last);
            TestTrue(TEXT("Manual restock accepted"),Deck.BeginRestock());
            TestFalse(TEXT("Double restock blocked"),Deck.BeginRestock());
            TestFalse(TEXT("Draw blocked during restock"),Deck.Reveal());
            TestEqual(TEXT("Cards remain discarded during animation"),Deck.Discard.Num(),14);
            Deck.FinishRestock();Deck.FinishRestock();
            TestEqual(TEXT("Full deck after restock, no automatic reveal"),Deck.DrawPile.Num(),14);
            TestEqual(TEXT("Discard cleared"),Deck.Discard.Num(),0);
            TestEqual(TEXT("No revealed bullet after restock"),Deck.Current,INDEX_NONE);
        }
        TestFalse(TEXT("Cannot restock non-empty deck"),Deck.BeginRestock());
        TestTrue(TEXT("Draw from stocked deck"),Deck.Reveal());
        TestFalse(TEXT("Cannot restock while revealing last card"),Deck.BeginRestock());
        const int32 Id=Deck.Current,Count=Deck.DrawPile.Num();
        TestFalse(TEXT("Repeated click blocked while revealing"),Deck.Reveal());
        TestEqual(TEXT("Blocked click preserves current"),Deck.Current,Id);
        TestEqual(TEXT("Blocked click preserves count"),Deck.DrawPile.Num(),Count);
        TSet<int32> All;for(int32 V:Deck.DrawPile)All.Add(V);for(int32 V:Deck.Discard)All.Add(V);All.Add(Id);
        TestEqual(TEXT("No cards lost or duplicated"),All.Num(),14);
        TestEqual(TEXT("Conservation across piles"),Deck.DrawPile.Num()+Deck.Discard.Num()+1,14);
        if(I<14){FirstCycle.Add(Id);Types[FHookBulletDeckState::TypeOf(Id)]++;}
        if(I==13)TestEqual(TEXT("Last draw shows zero"),Count,0);
        if(I==14)TestEqual(TEXT("Next draw recycles then consumes one"),Count,13);
        Deck.Finish();
        TestEqual(TEXT("Revealed bullet remains on top of discard"),Deck.Discard.Last(),Deck.Current);
        TestEqual(TEXT("Finished reveal belongs to discard, not a separate card"),Deck.DrawPile.Num()+Deck.Discard.Num(),14);
        const int32 DiscardCount=Deck.Discard.Num();Deck.Finish();
        TestEqual(TEXT("Repeated finish cannot duplicate discard"),Deck.Discard.Num(),DiscardCount);
    }
    TestEqual(TEXT("First cycle draws each physical card once"),FirstCycle.Num(),14);
    TestEqual(TEXT("Five Eat Lead cards"),Types[0],5);
    for(int32 I=1;I<10;++I)TestEqual(TEXT("One copy of other bullets"),Types[I],1);
    return true;
}
#endif
