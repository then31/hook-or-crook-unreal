#include "LocalDuelState.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
static void PassActions(FHookLocalDuel& D)
{for(int32 N=0;N<100&&(D.Phase==EHookDuelPhase::Response||D.Phase==EHookDuelPhase::ActionChoice);++N)D.Continue(D.DecisionPlayer());}
static void PassReveal(FHookLocalDuel& D)
{while(D.Phase==EHookDuelPhase::RevealResponse)D.Continue(D.DecisionPlayer());}
static void PassAfterDamage(FHookLocalDuel& D)
{while(D.Phase==EHookDuelPhase::Retaliation||D.Phase==EHookDuelPhase::GlobalResponse)D.Continue(D.DecisionPlayer());}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookBetaMatchTest,"HookOrCrook.Beta.PlayerCountsAndElimination",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookBetaMatchTest::RunTest(const FString&)
{
    for(int32 Count=2;Count<=6;++Count)for(int32 Level=0;Level<3;++Level)
    {
        FHookLocalDuel D(581+Count,Count,Level);
        TestEqual(TEXT("Selected player count applied"),D.PlayerCount,Count);
        TestEqual(TEXT("Selected difficulty applied"),D.Difficulty,Level);
        for(int32 P=0;P<Count;++P)
        {
            const auto V=D.ViewFor(P);
            TestEqual(TEXT("Starting hand follows table size"),V.OwnHand.Num(),Count<=5?5:4);
            TestEqual(TEXT("Public count for every seat"),V.CardCounts.Num(),Count);
            for(int32 Other=0;Other<Count;++Other)if(Other!=P)
                for(int32 Id:V.OwnHand)TestFalse(TEXT("Private cards never enter another view"),D.Hands[Other].Contains(Id));
        }
        TestFalse(TEXT("Out of bounds draw"),D.DrawOne(Count));
        int32 Steps=0;
        while(D.Phase!=EHookDuelPhase::Finished&&Steps++<15000)
        {
            const int32 P=D.DecisionPlayer();
            const int32 Card=D.BotCard(P);
            if(Card!=INDEX_NONE){TestTrue(TEXT("Bot only plays legal cards"),D.Play(P,Card));}
            else if(D.Phase==EHookDuelPhase::ChooseTarget)
            {
                const int32 T=D.BotTarget(P);
                TestTrue(TEXT("Target is living opponent"),T>=0&&T<Count&&T!=P&&D.Wounds[T]<4);
                D.ChooseTarget(P,T);
            }
            else if(D.Phase==EHookDuelPhase::Attack||D.Phase==EHookDuelPhase::ExtraShot)D.BeginShot(P);
            else if(D.Phase==EHookDuelPhase::Revealing)D.BulletReady();
            else if(D.Phase==EHookDuelPhase::Defense)D.Resolve(P);
            else D.Continue(P);
            TestTrue(TEXT("All configured cards conserved"),D.ConservesCards());
            if(D.Phase==EHookDuelPhase::AwaitTurn)TestTrue(TEXT("Eliminated seats skipped"),D.Wounds[D.Active]<4);
        }
        TestTrue(TEXT("Every configured match reaches victory"),D.Phase==EHookDuelPhase::Finished);
        int32 Living=0;
        for(int32 P=0;P<Count;++P){if(D.Wounds[P]<4)++Living;else TestTrue(TEXT("Eliminated hand discarded"),D.Hands[P].IsEmpty());}
        TestTrue(TEXT("At most one winner after simultaneous effects"),Living<=1);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookBetaDifficultyTest,"HookOrCrook.Beta.DifficultyPolicy",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookBetaDifficultyTest::RunTest(const FString&)
{
    FHookLocalDuel D(15,6,2);D.Wounds[4]=3;D.Wounds[2]=1;
    for(int32 I=0;I<30;++I)TestEqual(TEXT("Hard bot prioritizes wounded public target"),D.BotTarget(1),4);
    D.Wounds[4]=4;
    TestEqual(TEXT("Eliminated target excluded"),D.BotTarget(1),2);
    D.Phase=EHookDuelPhase::Defense;D.Target=1;
    D.Hands[1]={4,56};D.Wounds[1]=1;
    TestEqual(TEXT("Hard bot prioritizes shield"),D.BotCard(1),56);
    D.bBlocked=true;D.Shield[1]=true;
    TestEqual(TEXT("Hard bot conserves remedy at one wound"),D.BotCard(1),INDEX_NONE);
    D.Wounds[1]=2;
    TestEqual(TEXT("Hard bot heals at two wounds"),D.BotCard(1),4);
    D.Difficulty=1;D.Wounds[1]=1;
    TestEqual(TEXT("Normal bot heals whenever useful"),D.BotCard(1),4);
    D.Difficulty=0;int32 Skips=0,Plays=0;
    for(int32 I=0;I<100;++I){if(D.BotCard(1)==INDEX_NONE)++Skips;else ++Plays;}
    TestTrue(TEXT("Easy bot sometimes misses opportunity"),Skips>0&&Plays>0);
    return true;
}
#endif
