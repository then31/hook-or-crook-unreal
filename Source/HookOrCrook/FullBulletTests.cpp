#include "LocalDuelState.h"
#include "BulletDeckState.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
static void PassActions(FHookLocalDuel& D)
{for(int32 N=0;N<100&&(D.Phase==EHookDuelPhase::Response||D.Phase==EHookDuelPhase::ActionChoice);++N)D.Continue(D.DecisionPlayer());}
static void PassReveal(FHookLocalDuel& D)
{while(D.Phase==EHookDuelPhase::RevealResponse)D.Continue(D.DecisionPlayer());}
static void PassAfterDamage(FHookLocalDuel& D)
{while(D.Phase==EHookDuelPhase::Retaliation||D.Phase==EHookDuelPhase::GlobalResponse)D.Continue(D.DecisionPlayer());}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookFullBulletEffects,"HookOrCrook.Bullets.FullEffects",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookFullBulletEffects::RunTest(const FString&)
{
    auto Ready=[](FHookLocalDuel& D,int32 Type){D.Continue(0);D.ChooseTarget(0,1);D.BeginShot(0);D.BulletReady(Type);PassReveal(D);D.Continue(1);};
    for(int32 Type=0;Type<10;++Type)
    {
        FHookLocalDuel D(1,3);D.Wounds[1]=2;Ready(D,Type);int32 Cards=D.Hands[1].Num();
        if(Type!=2)TestTrue(TEXT("Effect resolves"),D.Resolve(1));
        if(Type<=4)TestEqual(TEXT("Damage bullet"),D.Wounds[1],3);
        if(Type==2){TestEqual(TEXT("Global damage"),D.Wounds[0],1);TestEqual(TEXT("Global damage reaches third player"),D.Wounds[2],1);TestEqual(TEXT("Exploded once"),D.Blasts,1);TestTrue(TEXT("Primary earns No Target"),D.NoTarget[1]);}
        if(Type==3){TestTrue(TEXT("Bite requires choice"),D.Phase==EHookDuelPhase::BiteTarget);TestTrue(TEXT("Bite target"),D.ChooseTarget(1,2));D.Continue(2);D.Resolve(2);TestEqual(TEXT("Secondary wound"),D.Wounds[2],1);}
        if(Type==4)TestTrue(TEXT("Poison on hit"),D.Poison[1]);
        if(Type==5)TestEqual(TEXT("Freeze duration"),D.Frozen[1],2);
        if(Type==6)TestEqual(TEXT("Heal"),D.Wounds[1],1);
        if(Type==7)TestEqual(TEXT("Miss"),D.Wounds[1],2);
        if(Type==8)TestEqual(TEXT("Reload"),D.Hands[1].Num(),Cards+1);
        if(Type==9){TestTrue(TEXT("Shocker choice"),D.Phase==EHookDuelPhase::DiscardChoice);TestTrue(TEXT("Chosen discard"),D.Play(1,D.Hands[1][0]));TestEqual(TEXT("Discard one"),D.Hands[1].Num(),Cards-1);TestEqual(TEXT("No played effect"),D.Wounds[1],2);}
        TestTrue(TEXT("Actions conserved"),D.ConservesCards());
        FHookLocalDuel F(1,3);F.Frozen[1]=2;F.Wounds[1]=2;Ready(F,Type);int32 Before=F.Hands[1].Num();if(Type!=2)F.Resolve(1);
        TestEqual(TEXT("Frozen immune to every bullet"),F.Wounds[1],2);TestEqual(TEXT("Frozen immune to hand effects"),F.Hands[1].Num(),Before);
    }
    for(int32 Type:{0,1,3,4}){FHookLocalDuel D(1,3);Ready(D,Type);D.Hands[1]={56};TestEqual(TEXT("Shield legality"),D.Play(1,56),Type!=1);PassActions(D);D.Resolve(1);TestEqual(TEXT("Shield damage behavior"),D.Wounds[1],Type==1?1:0);TestFalse(TEXT("Blocked venom"),D.Poison[1]);}
    FHookLocalDuel B(1);B.Wounds[0]=B.Wounds[1]=3;Ready(B,3);B.Resolve(1);TestTrue(TEXT("Dead Bite recipient still chooses"),B.ChooseTarget(1,0));B.Continue(0);B.Resolve(0);TestTrue(TEXT("Bite double elimination ends"),B.Phase==EHookDuelPhase::Finished);TestEqual(TEXT("Bite draw"),B.Winner,INDEX_NONE);
    FHookLocalDuel G(1);G.Wounds[0]=G.Wounds[1]=3;Ready(G,2);TestTrue(TEXT("Global simultaneous draw"),G.Phase==EHookDuelPhase::Finished&&G.Winner==INDEX_NONE);
    FHookLocalDuel P(1,3);P.Poison[0]=true;P.Hands[0].Add(4);int32 N=P.Hands[0].Num();P.Continue(0);TestEqual(TEXT("Poison decision precedes draw"),P.Hands[0].Num(),N);P.Play(0,4);PassActions(P);P.Continue(0);TestEqual(TEXT("Remedy before poison tick"),P.Wounds[0],0);
    FHookLocalDuel F(1,3);F.Frozen[0]=2;N=F.Hands[0].Num();F.Continue(0);F.Continue(0);TestEqual(TEXT("Frozen draws once"),F.Hands[0].Num(),N+1);TestTrue(TEXT("Frozen skips turn"),F.Phase==EHookDuelPhase::Result&&F.Frozen[0]==0);
    FHookLocalDuel T(1,3);T.NoTarget[1]=true;TestFalse(TEXT("No Target respected"),T.LegalPrimary(0,1));T.NoTarget[2]=true;TestTrue(TEXT("No Target fallback"),T.LegalPrimary(0,1));
    return true;
}
// @#$%! (decisión del usuario, 22/12/2026): se presenta como las demás, hiere a todos sin cortar lo pendiente y vuelve al mazo.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookBlastRules,"HookOrCrook.Bullets.BlastLikeTheOthers",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookBlastRules::RunTest(const FString&)
{
    auto Fire=[](FHookLocalDuel& D){for(auto& H:D.Hands){D.Discard.Append(H);H.Reset();}D.Continue(0);D.ChooseTarget(0,1);D.BeginShot(0);D.BulletReady(2);};
    auto Hold=[](FHookLocalDuel& D,int32 P,int32 Id){D.Draw.Remove(Id);D.Discard.Remove(Id);for(auto& H:D.Hands)H.Remove(Id);D.Hands[P].Add(Id);};
    {
        FHookLocalDuel D(3,4);Fire(D);
        TestTrue(TEXT("Blast opens the usual reveal window"),D.Phase==EHookDuelPhase::RevealResponse&&D.Blasts==0&&D.Wounds[0]==0);
        D.Wounds[2]=1;Hold(D,1,4);D.Wounds[1]=1;TestTrue(TEXT("Quick card before the blast"),D.Play(1,4));PassActions(D);
        TestEqual(TEXT("Remedy healed first"),D.Wounds[1],0);D.Noon=1;D.Frozen[3]=2;PassReveal(D);
        TestTrue(TEXT("Everyone hurt once, frozen immune"),D.Blasts==1&&D.Wounds[0]==1&&D.Wounds[1]==1&&D.Wounds[2]==2&&D.Wounds[3]==0);
        TestTrue(TEXT("Survivors may retaliate"),D.Phase==EHookDuelPhase::Retaliation&&D.Target==1);
        PassAfterDamage(D);TestTrue(TEXT("High Noon continues after the blast"),D.Phase==EHookDuelPhase::ExtraShot&&D.Noon==0);
        TestTrue(TEXT("Cards conserved after the blast"),D.ConservesCards());
    }
    {
        FHookLocalDuel D(3,3);Fire(D);PassReveal(D);D.Continue(1);Hold(D,2,28);
        TestTrue(TEXT("Any survivor may play Payback"),D.Target==2&&D.Play(2,28));PassActions(D);PassAfterDamage(D);
        TestTrue(TEXT("One Payback, two more wounds"),D.Wounds[0]==2&&D.Wounds[1]==2&&D.Wounds[2]==1&&D.Phase==EHookDuelPhase::Result);
    }
    {
        FHookLocalDuel D(3,2);Fire(D);D.DuelRepeats=1;PassReveal(D);
        TestTrue(TEXT("Bullseyes in a duel repeats on the primary"),D.Wounds[0]==1&&D.Wounds[1]==2);
    }
    {
        FHookLocalDuel D(3,3);FHookBulletDeckState B(3);D.Bullets=&B;B.DrawPile.Remove(6);B.Current=6;B.Discard={6};B.DrawPile.Remove(11);B.DrawPile.Insert(11,0);
        Fire(D);Hold(D,1,48);TestTrue(TEXT("Sleight of Hand can swap the blast away"),D.Play(1,48));PassActions(D);
        TestTrue(TEXT("Swapped for Miss!, blast at the bottom"),D.BulletType==7&&B.DrawPile[0]==6&&D.Blasts==0);
        PassReveal(D);TestTrue(TEXT("The new bullet reaches the primary"),D.Phase==EHookDuelPhase::AwaitDefense&&D.Target==1&&D.Wounds[0]==0);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookFullBulletMatches,"HookOrCrook.Bullets.FullDeckMatches",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookFullBulletMatches::RunTest(const FString&)
{
    for(int32 Count=2;Count<=6;++Count)for(int32 Level=0;Level<3;++Level)for(int32 Seed=1;Seed<=12;++Seed)
    {
        FHookLocalDuel D(Seed,Count,Level);FHookBulletDeckState B(Seed);D.Bullets=&B;int32 Steps=0;
        while(D.Phase!=EHookDuelPhase::Finished&&Steps++<20000)
        {
            int32 P=D.DecisionPlayer(),Card=D.BotCard(P);bool Moved=false;
            if(Card!=INDEX_NONE)Moved=D.Play(P,Card);
            else if(D.Phase==EHookDuelPhase::ChooseTarget||D.Phase==EHookDuelPhase::BiteTarget)Moved=D.ChooseTarget(P,D.BotTarget(P));
            else if(D.Phase==EHookDuelPhase::Attack||D.Phase==EHookDuelPhase::ExtraShot)Moved=D.BeginShot(P);
            else if(D.Phase==EHookDuelPhase::Revealing){if(B.DrawPile.IsEmpty()){B.BeginRestock();B.FinishRestock();}B.Reveal();B.Finish();Moved=D.BulletReady(B.TypeOf(B.Current));}
            else if(D.Phase==EHookDuelPhase::Defense)Moved=D.Resolve(P);
            else Moved=D.Continue(P);
            if(!Moved){AddError(FString::Printf(TEXT("Match stalled: count=%d level=%d seed=%d phase=%d owner=%d"),Count,Level,Seed,int32(D.Phase),P));return false;}
            if(!D.ConservesCards()){AddError(TEXT("Action conservation failed"));return false;}
            TestEqual(TEXT("Bullet conservation"),B.DrawPile.Num()+B.Discard.Num(),14);
        }
        TestTrue(TEXT("All full deck matches end"),D.Phase==EHookDuelPhase::Finished);
    }
    return true;
}
#endif
