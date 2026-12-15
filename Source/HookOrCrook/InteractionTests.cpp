#include "InteractionState.h"
#include "FanHand.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookInteractionTest,"HookOrCrook.Interaction.SelectionAndConservation",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookInteractionTest::RunTest(const FString& Parameters)
{
    FHookInteractionState State;
    TestFalse(TEXT("Cannot play without selection"),State.Play());
    TestFalse(TEXT("Cannot choose target before card"),State.SelectTarget(1));
    TestFalse(TEXT("Reject unknown card"),State.SelectCard(8));
    State.SelectCard(0);
    TestFalse(TEXT("Cannot play before choosing target"),State.Play());
    TestFalse(TEXT("Cannot target self"),State.SelectTarget(0));
    TestFalse(TEXT("Reject invalid rival"),State.SelectTarget(6));
    State.SelectTarget(2);
    State.SelectCard(1);
    TestFalse(TEXT("Changing card resets target"),State.CanPlay());
    State.SelectTarget(3);
    TestTrue(TEXT("Valid play"),State.Play());
    TestEqual(TEXT("Exactly one card removed"),State.Hand.Num(),3);
    TestEqual(TEXT("Correct card played"),State.LastPlayed,1);
    TestEqual(TEXT("Correct target retained"),State.LastTarget,3);
    TestFalse(TEXT("Double play rejected"),State.Play());
    TestFalse(TEXT("Played card cannot be selected"),State.SelectCard(1));
    State.SelectCard(0);State.SelectTarget(1);State.Cancel();
    TestFalse(TEXT("Cancel blocks play"),State.CanPlay());
    TestEqual(TEXT("Cancel preserves cards"),State.Hand.Num(),3);
    for(int Id:TArray<int32>(State.Hand)){State.SelectCard(Id);State.SelectTarget(5);TestTrue(TEXT("Remaining card plays"),State.Play());}
    TestTrue(TEXT("Empty hand handled"),State.Hand.IsEmpty());
    TestEqual(TEXT("All four cards accounted for"),State.PlayedCount,4);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookLargeHandTest,"HookOrCrook.Interaction.LargeHand",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookLargeHandTest::RunTest(const FString& Parameters)
{
    FHookInteractionState State;
    for(int I=0;I<116;++I)State.AddPreviewCard();
    TestEqual(TEXT("No gameplay hand cap"),State.Hand.Num(),120);
    State.SelectCard(116);State.SelectTarget(2);
    TestTrue(TEXT("Can play a late duplicate illustration"),State.Play());
    TestTrue(TEXT("Other copy of same illustration survives"),State.Hand.Contains(0));
    TestFalse(TEXT("Only selected physical card removed"),State.Hand.Contains(116));
    TestEqual(TEXT("Large hand conservation"),State.Hand.Num()+State.PlayedCount,120);
    for(int N:TArray<int>{0,1,4,12,40,120})
    {
        FHookFanLayout First(N,1080,0),Last(N,1080,1000000);
        if(N>0){TestTrue(TEXT("First card reachable"),First.Center(0).X>0);TestTrue(TEXT("Last card reachable"),Last.Center(N-1).X<1080);}
        if(N>20)TestTrue(TEXT("Large hands scroll"),First.MaxOffset()>0);
        TestTrue(TEXT("Nonnegative scroll offset"),Last.Offset>=0);
    }
    return true;
}
#endif

