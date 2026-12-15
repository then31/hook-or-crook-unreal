#include "HandSelectionPolicy.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
namespace HookHandSelectionTest
{
void Give(FHookLocalDuel& D,int32 P,int32 Id)
{D.Draw.Remove(Id);D.Discard.Remove(Id);for(int32 I=0;I<D.PlayerCount;++I)D.Hands[I].Remove(Id);D.Hands[P].Add(Id);}
void Begin(FHookLocalDuel& D,int32 Card)
{D.Continue(0);D.ChooseTarget(0,1);Give(D,0,Card);D.Play(0,Card);for(int32 I=0;I<30&&D.Phase==EHookDuelPhase::Response;++I)D.PassResponse(D.DecisionPlayer());}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookHandSelectionTest,"HookOrCrook.UI.HandDiscardBatch",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookHandSelectionTest::RunTest(const FString&)
{
    using namespace HookHandSelectionTest;
    using Policy=FHookHandSelectionPolicy;
    FHookLocalDuel D(42,4);Begin(D,44);
    TestTrue(TEXT("Second Wind enters own-hand selection"),Policy::Active(D,0));
    const auto Before=D.Hands[0],Other=D.ViewFor(1).OwnHand;const auto Discard=D.Discard;
    const int32 A=Before[0],B=Before[1];
    for(const TArray<int32>& Invalid:TArray<TArray<int32>>{{},{A},{A,A},{A,B,Before[2]},{A,999}})
    {TestFalse(TEXT("Incomplete, repeated, excessive and foreign selections rejected"),Policy::Commit(D,0,Invalid));TestTrue(TEXT("Invalid batch cannot partially discard"),D.Hands[0]==Before&&D.Discard==Discard);}
    TestFalse(TEXT("Cannot confirm for another player"),Policy::Commit(D,1,{A,B}));
    TestTrue(TEXT("Both Wind discards confirmed together"),Policy::Commit(D,0,{A,B}));
    TestFalse(TEXT("Decision complete"),Policy::Active(D,0));
    TestTrue(TEXT("Chosen cards and resolving action enter discard"),D.Discard.Contains(A)&&D.Discard.Contains(B)&&D.Discard.Contains(44));
    TestEqual(TEXT("Exactly two removed"),D.Hands[0].Num(),Before.Num()-2);
    TestTrue(TEXT("Other hand stays private and unchanged"),D.ViewFor(1).OwnHand==Other);
    TestTrue(TEXT("Wind card conservation"),D.ConservesCards());
    TestFalse(TEXT("Double confirmation rejected"),Policy::Commit(D,0,{A,B}));
    for(int32 Count=0;Count<=2;++Count)
    {
        D=FHookLocalDuel(91,4);Begin(D,8);
        TestTrue(TEXT("Guns Down offers local optional selection"),Policy::Active(D,0)&&Policy::Optional(D));
        const int32 OwnCount=D.Hands[0].Num(),Drawn=D.DrawnCards;const auto NextHand=D.Hands[1];
        TArray<int32> Selected;for(int32 I=0;I<Count;++I)Selected.Add(D.Hands[0][I]);
        TestTrue(TEXT("Zero, one or two cards commit"),Policy::Commit(D,0,Selected));
        TestEqual(TEXT("Only selected amount is redrawn"),D.DrawnCards-Drawn,Count);
        TestEqual(TEXT("Guns replacement count unchanged"),D.Hands[0].Num(),OwnCount);
        TestEqual(TEXT("Next player still has their own decision"),D.ChoiceActor,1);
        TestTrue(TEXT("Batch does not spill into next player"),D.Hands[1]==NextHand);
        for(int32 Id:Selected)TestTrue(TEXT("Selected card discarded"),D.Discard.Contains(Id));
        TestTrue(TEXT("Guns card conservation"),D.ConservesCards());
    }
    D=FHookLocalDuel(23,4);D.Active=1;D.Target=0;D.Phase=EHookDuelPhase::DiscardChoice;
    const int32 Card=D.Hands[0][0];const int32 OldCount=D.Hands[0].Num();
    TestFalse(TEXT("Shocker mandatory selection"),Policy::CanConfirm(D,0,{}));
    TestTrue(TEXT("Shocker uses same hand control"),Policy::Commit(D,0,{Card}));
    TestEqual(TEXT("Shocker discards exactly one"),D.Hands[0].Num(),OldCount-1);
    TestTrue(TEXT("Shocker conserves all physical cards"),D.ConservesCards());
    return true;
}
#endif
