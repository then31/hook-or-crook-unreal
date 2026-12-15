#include "LocalDuelState.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
static void PassActions(FHookLocalDuel& D)
{for(int32 N=0;N<100&&(D.Phase==EHookDuelPhase::Response||D.Phase==EHookDuelPhase::ActionChoice);++N)D.Continue(D.DecisionPlayer());}
static void PassReveal(FHookLocalDuel& D)
{while(D.Phase==EHookDuelPhase::RevealResponse)D.Continue(D.DecisionPlayer());}
static void PassAfterDamage(FHookLocalDuel& D)
{while(D.Phase==EHookDuelPhase::Retaliation||D.Phase==EHookDuelPhase::GlobalResponse)D.Continue(D.DecisionPlayer());}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookDuelTest,"HookOrCrook.Duel.TurnDefenseAndVictory",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookDuelTest::RunTest(const FString&)
{
    FHookLocalDuel D(15);
    TestEqual(TEXT("Five cards per player"),D.Hands[0].Num(),5);
    TestEqual(TEXT("Both hands dealt"),D.Hands[1].Num(),5);
    TestEqual(TEXT("Shared deck"),D.Draw.Num(),58);
    TestEqual(TEXT("Own initial hand available"),D.ViewFor(0).OwnHand.Num(),5);
    TestFalse(TEXT("Wrong player cannot start"),D.Continue(1));
    TestTrue(TEXT("Active player starts"),D.Continue(0));
    TestEqual(TEXT("Normal draw once"),D.Hands[0].Num(),6);
    TestFalse(TEXT("Duplicate start rejected"),D.Continue(0));
    TestFalse(TEXT("Self target rejected"),D.ChooseTarget(0,0));
    TestFalse(TEXT("Wrong player cannot aim"),D.ChooseTarget(1,0));
    TestTrue(TEXT("Choose rival"),D.ChooseTarget(0,1));
    const TArray<int32> AttackerHand=D.Hands[0];
    TestTrue(TEXT("Fire"),D.BeginShot(0));
    TestTrue(TEXT("Revealing preserves visible attacker hand"),D.ViewFor(0).OwnHand==AttackerHand);
    TestFalse(TEXT("Double fire rejected"),D.BeginShot(0));
    TestFalse(TEXT("Cannot resolve during reveal"),D.Resolve(1));
    TestTrue(TEXT("Reveal completes"),D.BulletReady());
    TestTrue(TEXT("Defender phase does not change local hand"),D.ViewFor(0).OwnHand==AttackerHand);
    PassReveal(D);
    TestTrue(TEXT("Defender receives control"),D.Continue(1));
    // Move an actual Shield to the defender without duplicating a physical card.
    const int32 Shield=56;D.Draw.Remove(Shield);D.Hands[0].Remove(Shield);D.Hands[1].Remove(Shield);D.Hands[1].Add(Shield);
    TestFalse(TEXT("Attacker cannot use defender card"),D.Play(0,Shield));
    TestTrue(TEXT("Shield blocks normal damage"),D.Play(1,Shield));
    TestFalse(TEXT("Card cannot be played twice"),D.Play(1,Shield));
    PassActions(D);
    TestTrue(TEXT("Resolve blocked shot"),D.Resolve(1));
    TestEqual(TEXT("Shield prevented wound"),D.Wounds[1],0);
    TestTrue(TEXT("Result preserves defender hand"),D.ViewFor(1).OwnHand==D.Hands[1]);
    TestTrue(TEXT("Played shield remains in discard across resolution"),D.Discard.Contains(Shield));
    TestFalse(TEXT("Damage cannot resolve twice"),D.Resolve(1));
    TestTrue(TEXT("Pass turn"),D.Continue(1));
    TestEqual(TEXT("Clockwise active player"),D.Active,1);
    TestTrue(TEXT("All physical actions conserved"),D.ConservesCards());
    for(int32 I=0;I<8&&D.Phase!=EHookDuelPhase::Finished;++I)
    {
        const int32 A=D.Active,T=1-A;
        D.Continue(A);D.ChooseTarget(A,T);D.BeginShot(A);D.BulletReady();PassReveal(D);D.Continue(T);D.Resolve(T);PassAfterDamage(D);
        TestTrue(TEXT("Conservation through damage"),D.ConservesCards());
        if(D.Phase!=EHookDuelPhase::Finished)D.Continue(T);
    }
    TestTrue(TEXT("Fourth wound ends match"),D.Phase==EHookDuelPhase::Finished);
    TestEqual(TEXT("Eliminated hand discarded"),D.Hands[1-D.Winner].Num(),0);
    TestFalse(TEXT("No commands after victory"),D.BeginShot(D.Winner));
    FHookLocalDuel Fresh;
    TestEqual(TEXT("Restart clears wounds"),Fresh.Wounds[0]+Fresh.Wounds[1],0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookDuelHealingTest,"HookOrCrook.Duel.HealingAndRecycling",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookDuelHealingTest::RunTest(const FString&)
{
    FHookLocalDuel D;
    D.Continue(0);D.ChooseTarget(0,1);
    const int32 Remedy=4;D.Draw.Remove(Remedy);D.Hands[1].Remove(Remedy);D.Hands[0].Remove(Remedy);D.Hands[0].Add(Remedy);
    TestFalse(TEXT("No ineffective healing"),D.Play(0,Remedy));
    D.Wounds[0]=3;
    TestTrue(TEXT("Remedy usable before lethal damage"),D.Play(0,Remedy));
    PassActions(D);
    TestEqual(TEXT("Exactly one wound healed"),D.Wounds[0],2);
    TestTrue(TEXT("Healing conserves cards"),D.ConservesCards());
    while(!D.Draw.IsEmpty())D.DrawOne(0);
    const int32 Before=D.Hands[0].Num();
    TestTrue(TEXT("Empty deck recycles discard"),D.DrawOne(0));
    TestEqual(TEXT("One card drawn after recycle"),D.Hands[0].Num(),Before+1);
    TestEqual(TEXT("Recycle recorded for animation"),D.Recycles,1);
    TestTrue(TEXT("Recycle preserves all 68 cards"),D.ConservesCards());
    TestFalse(TEXT("Exhausted deck and discard handled"),D.DrawOne(0));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookFixedViewTest,"HookOrCrook.Duel.FixedPlayerPrivacy",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookFixedViewTest::RunTest(const FString&)
{
    FHookLocalDuel D(15);
    auto CheckViews=[&]()
    {
        for(int32 P=0;P<2;++P)
        {
            const auto V=D.ViewFor(P);
            TestTrue(TEXT("Projection contains exactly own cards"),V.OwnHand==D.Hands[P]);
            TestEqual(TEXT("Only public count for rival"),V.OpponentCardCount,D.Hands[1-P].Num());
            for(int32 Id:V.OwnHand)TestFalse(TEXT("No opponent card ID in projection"),D.Hands[1-P].Contains(Id));
        }
    };
    CheckViews();
    for(int32 N=0;N<2;++N)
    {
        const int32 A=D.Active,T=1-A;
        D.Continue(A);CheckViews();D.ChooseTarget(A,T);CheckViews();
        D.BeginShot(A);CheckViews();D.BulletReady();PassReveal(D);CheckViews();D.Continue(T);CheckViews();
        TestFalse(TEXT("Attacker cannot resolve defender event"),D.Resolve(A));
        const int32 OtherId=D.Hands[A][0];
        TestFalse(TEXT("Defender cannot play opponent private card"),D.Play(T,OtherId));
        D.Resolve(T);PassAfterDamage(D);CheckViews();D.Continue(T);CheckViews();
    }
    TestTrue(TEXT("Invalid viewer receives no cards"),D.ViewFor(2).OwnHand.IsEmpty());
    TestTrue(TEXT("View projections do not mutate game"),D.ConservesCards());
    return true;
}
#endif
