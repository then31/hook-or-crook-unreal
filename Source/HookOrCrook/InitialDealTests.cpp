#include "InitialDealState.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookInitialDealTest,"HookOrCrook.Actions.InitialDeal",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookInitialDealTest::RunTest(const FString&)
{
    for(int32 Players=2;Players<=10;++Players)
    {
        FHookInitialDealState Deal(Players,42);TArray<int32> Hand;
        const int32 Total=Players<=4?68:(Players<=7?67:66);
        TestEqual(TEXT("Deck respects Payback setup"),Deal.DrawPile.Num(),Total);
        TestTrue(TEXT("First click starts"),Deal.Begin());TestFalse(TEXT("Double click cannot restart"),Deal.Begin());
        Deal.Advance(.01f,Hand);TestEqual(TEXT("First card leaves independently"),Hand.Num(),1);
        TestEqual(TEXT("Counter decrements per card"),Deal.DrawPile.Num(),Total-1);
        Deal.Advance(-1,Hand);TestEqual(TEXT("Negative delta ignored"),Hand.Num(),1);
        for(int32 Frame=0;Frame<180;++Frame)Deal.Advance(1.f/60,Hand);
        TestEqual(TEXT("Correct opening hand"),Hand.Num(),Players<=5?5:4);
        TSet<int32> All;for(int32 Id:Hand)All.Add(Id);for(int32 Id:Deal.DrawPile)All.Add(Id);
        TestEqual(TEXT("Physical cards conserved"),All.Num(),Total);
        TestFalse(TEXT("Finished animation unlocks hand"),Deal.bDealing);
        TestFalse(TEXT("Cannot deal opening hand twice"),Deal.Begin());
    }
    return true;
}
#endif
