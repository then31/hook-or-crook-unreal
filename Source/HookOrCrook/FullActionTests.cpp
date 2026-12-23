#include "LocalDuelState.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
namespace HookRulesTest
{
void Give(FHookLocalDuel& D,int32 P,int32 Id)
{D.Draw.Remove(Id);D.Discard.Remove(Id);for(int32 I=0;I<D.PlayerCount;++I)D.Hands[I].Remove(Id);D.Hands[P].Add(Id);}
FHookLocalDuel Fresh(int32 Players=4)
{FHookLocalDuel D(42,Players,2);for(int32 I=0;I<Players;++I){D.Draw.Append(D.Hands[I]);D.Hands[I].Reset();}D.Continue(0);D.ChooseTarget(0,1);return D;}
void Settle(FHookLocalDuel& D)
{for(int32 I=0;I<200&&(D.Phase==EHookDuelPhase::Response||D.Phase==EHookDuelPhase::ActionChoice);++I)D.Continue(D.DecisionPlayer());}
void OneResolution(FHookLocalDuel& D)
{const int32 N=D.Stack.Num();for(int32 I=0;I<6&&D.Stack.Num()==N;++I)D.PassResponse(D.DecisionPlayer());}
void Reveal(FHookLocalDuel& D,int32 Type)
{D.BeginShot(0);D.BulletReady(Type);while(D.Phase==EHookDuelPhase::RevealResponse)D.Continue(D.DecisionPlayer());if(D.Phase==EHookDuelPhase::AwaitDefense)D.Continue(D.DecisionPlayer());}
void FinishEffects(FHookLocalDuel& D)
{for(int32 I=0;I<100;++I){int32 P=D.DecisionPlayer();if(D.Phase==EHookDuelPhase::Defense)D.Resolve(P);else if(D.Phase==EHookDuelPhase::AwaitDefense||D.Phase==EHookDuelPhase::Retaliation||D.Phase==EHookDuelPhase::GlobalResponse)D.Continue(P);else break;}}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookAllActions,"HookOrCrook.Actions.AllSeventeenEffects",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookAllActions::RunTest(const FString&)
{
    using namespace HookRulesTest;
    // Bullseyes (v0.8): one extra target is declared before spending the card.
    auto D=Fresh();Give(D,0,0);TestTrue(TEXT("Bullseyes available in attack"),D.Play(0,0));
    TestFalse(TEXT("Invalid target rejected"),D.ChooseAction(0,0));TestTrue(TEXT("Uncommitted card remains owned"),D.Hands[0].Contains(0));
    D.ChooseAction(0,2);TestFalse(TEXT("No second Bullseyes choice"),D.Phase==EHookDuelPhase::ActionChoice);Settle(D);TestEqual(TEXT("Two distinct targets"),D.Targets.Num(),2);
    Reveal(D,0);FinishEffects(D);TestEqual(TEXT("Initial bullet reaches both targets"),D.Wounds[1]+D.Wounds[2]+D.Wounds[3],2);TestEqual(TEXT("Unchosen player safe"),D.Wounds[3],0);
    TestTrue(TEXT("Bullseyes conserves physical cards"),D.ConservesCards());
    // Remedy removes all negative states and exactly one wound.
    D=Fresh();Give(D,0,4);D.Wounds[0]=3;D.Frozen[0]=2;D.Poison[0]=true;D.Play(0,4);Settle(D);
    TestTrue(TEXT("Remedy effect"),D.Wounds[0]==2&&!D.Poison[0]&&!D.Frozen[0]);
    // Guns Down offers every participant a private optional discard, then grants actor one extra.
    D=Fresh();Give(D,0,8);Give(D,1,56);Give(D,1,57);int32 Before=D.Hands[0].Num();D.Play(0,8);OneResolution(D);
    while(D.Phase==EHookDuelPhase::ActionChoice){const int32 P=D.ChoiceActor;D.ChooseAction(P,P==1&&!D.Hands[1].IsEmpty()&&D.GunsDraw<2?D.Hands[1][0]:INDEX_NONE);}
    TestEqual(TEXT("Guns actor extra draw offsets played card"),D.Hands[0].Num(),Before);TestEqual(TEXT("Guns replaces selected cards"),D.Hands[1].Num(),2);TestTrue(TEXT("Guns conserves cards"),D.ConservesCards());
    // High Noon uses printed damage and only targets the primary on the follow-up.
    D=Fresh();Give(D,0,12);D.Play(0,12);Settle(D);Reveal(D,0);FinishEffects(D);
    TestTrue(TEXT("High Noon requests extra bullet"),D.Phase==EHookDuelPhase::ExtraShot);TestEqual(TEXT("Extra targets only primary"),D.Targets.Num(),1);
    D.BeginShot(0);D.BulletReady(7);while(D.Phase==EHookDuelPhase::RevealResponse)D.Continue(D.DecisionPlayer());FinishEffects(D);TestTrue(TEXT("Extra bullet does not retrigger Noon"),D.Phase==EHookDuelPhase::Result);
    // Overcharge stops piercing damage; the deterministic die has the real 2/6 success rule.
    D=Fresh();Reveal(D,1);Give(D,1,20);D.Play(1,20);Settle(D);TestTrue(TEXT("Overcharge rolls once"),D.RollFaces.Num()==1);D.Resolve(1);TestEqual(TEXT("Piercing prevented"),D.Wounds[1],0);
    // Peacemaker only exposes the chosen hand to its actor, with no public card identities in logs.
    for(int32 Seed=1;Seed<12;++Seed)
    {D=Fresh();D.Random.Initialize(Seed);Give(D,1,56);Give(D,0,24);D.Play(0,24);D.ChooseAction(0,1);OneResolution(D);TestTrue(TEXT("Private hand choice owned by actor"),D.ChoiceActor==0&&D.ChoiceOptions.Contains(56));const bool Steals=D.Choice==FHookLocalDuel::EChoice::PeekHand;D.ChooseAction(0,Steals?56:INDEX_NONE);TestEqual(TEXT("Peek takes only on marked face"),D.Hands[0].Contains(56),Steals);TestFalse(TEXT("Other player's view stays private"),D.ViewFor(2).OwnHand.Contains(56));TestTrue(TEXT("Peek conserves cards"),D.ConservesCards());}
    // Payback opens responses before a simultaneous, unavoidable batch; one use per turn.
    D=Fresh();Reveal(D,0);D.Resolve(1);Give(D,1,28);D.Play(1,28);Settle(D);D.Continue(1);TestTrue(TEXT("Payback response window"),D.Phase==EHookDuelPhase::GlobalResponse);FinishEffects(D);TestEqual(TEXT("Payback hits every other player"),D.Wounds[0]+D.Wounds[2]+D.Wounds[3],3);TestTrue(TEXT("Payback used this turn"),D.bPaybackUsed);
    // Quick Draw really reorders the authoritative physical bullet deck, keeping 14 unique bullets.
    FHookBulletDeckState B(3);D=Fresh();D.Bullets=&B;Give(D,0,32);D.Play(0,32);OneResolution(D);const int32 Chosen=D.ChoiceOptions.Last();D.ChooseAction(0,Chosen);TestEqual(TEXT("Quick Draw selected next bullet"),B.DrawPile.Last(),Chosen);TestEqual(TEXT("Quick Draw preserves bullet count"),B.DrawPile.Num(),14);
    // Return to Sender before reveal allows the active player to be the primary target.
    D=Fresh();Give(D,0,36);D.Play(0,36);Settle(D);TestEqual(TEXT("Sender attacks self"),D.Primary,0);TestTrue(TEXT("Self-directed bullet can fire"),D.BeginShot(0));
    D=Fresh();Reveal(D,0);Give(D,1,36);D.Play(1,36);Settle(D);TestTrue(TEXT("Sender gives new defender a window"),D.Target==0&&D.Phase==EHookDuelPhase::AwaitDefense);FinishEffects(D);TestEqual(TEXT("Sender damage only new defender"),D.Wounds[0],1);TestEqual(TEXT("Old defender safe"),D.Wounds[1],0);
    // Ruthless Negotiation transfers a physical instance without revealing its identity.
    D=Fresh();Give(D,1,56);Give(D,0,40);D.Play(0,40);D.ChooseAction(0,1);Settle(D);TestTrue(TEXT("Steal transfers card"),D.Hands[0].Contains(56)&&D.Hands[1].IsEmpty());TestTrue(TEXT("Steal conserves cards"),D.ConservesCards());
    // Second Wind holds its own card outside the recycle pile until both discards complete.
    D=Fresh();Give(D,0,44);Before=D.Hands[0].Num();D.Play(0,44);OneResolution(D);TestEqual(TEXT("Wind draws three before selection"),D.Hands[0].Num(),Before+2);TestFalse(TEXT("Resolving Wind is not recyclable"),D.Discard.Contains(44));TestFalse(TEXT("Mandatory choice cannot cancel"),D.CancelChoice(0));D.ChooseAction(0,D.ChoiceOptions[0]);TestTrue(TEXT("Second discard still required"),D.Phase==EHookDuelPhase::ActionChoice);D.ChooseAction(0,D.ChoiceOptions[0]);TestEqual(TEXT("Wind net hand size"),D.Hands[0].Num(),Before);TestTrue(TEXT("Wind conserved"),D.ConservesCards());
    // Sleight swaps the bottom, never the top, and replaces the public discard card.
    D=Fresh();B=FHookBulletDeckState(3);B.DrawPile={11,5,2};B.Current=0;B.Discard={0};D.Bullets=&B;D.BeginShot(0);D.BulletReady(0);Give(D,1,48);D.Play(1,48);Settle(D);TestEqual(TEXT("Sleight replacement is Miss"),D.BulletType,7);TestEqual(TEXT("Old bullet now bottom"),B.DrawPile[0],0);TestEqual(TEXT("Top bullet unchanged"),B.DrawPile.Last(),2);TestTrue(TEXT("New discard face"),B.Discard.Contains(11)&&!B.Discard.Contains(0));
    // Snakebite rolls per charge only on an initially non-damaging printed bullet.
    D=Fresh();Give(D,0,52);Give(D,0,53);D.Play(0,52);Settle(D);D.Play(0,53);Settle(D);Reveal(D,7);FinishEffects(D);TestEqual(TEXT("One Snake roll per charge"),D.RollFaces.Num(),2);
    D=Fresh();Give(D,0,52);D.Play(0,52);Settle(D);Reveal(D,0);D.bPrevented=true;FinishEffects(D);TestEqual(TEXT("Blocked normal bullet does not trigger Snake"),D.RollFaces.Num(),0);
    // Shield lasts through all normal hits this turn, including a subsequent effect.
    D=Fresh();Reveal(D,0);Give(D,1,56);D.Play(1,56);Settle(D);D.Effects.Add({1,0,0});FinishEffects(D);TestEqual(TEXT("Shield covers later normal hits"),D.Wounds[1],0);
    // Switcheroo (v0.8) offers any other living player and transfers the defense opportunity.
    D=Fresh();Reveal(D,0);Give(D,1,60);D.Play(1,60);TestTrue(TEXT("Any living player offered"),D.ChoiceOptions.Contains(0)&&D.ChoiceOptions.Contains(2)&&D.ChoiceOptions.Contains(3)&&!D.ChoiceOptions.Contains(1));D.ChooseAction(1,3);Settle(D);FinishEffects(D);TestEqual(TEXT("Switch target hit once"),D.Wounds[3],1);TestEqual(TEXT("Switch sender safe"),D.Wounds[1],0);
    // Trick Shot rolls once for every living player and never adds a duplicate target.
    D=Fresh();Give(D,0,64);D.Play(0,64);Settle(D);TestEqual(TEXT("Trick rolls every living player"),D.RollFaces.Num(),4);TSet<int32> Unique(D.Targets);TestEqual(TEXT("Trick targets unique"),Unique.Num(),D.Targets.Num());TestTrue(TEXT("All action instances conserved"),D.ConservesCards());
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookResponseChains,"HookOrCrook.Actions.CountersAndRedirectContexts",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookResponseChains::RunTest(const FString&)
{
    using namespace HookRulesTest;auto D=Fresh();Give(D,0,12);Give(D,1,16);Give(D,2,17);
    D.Play(0,12);TestEqual(TEXT("Pending action has no early effect"),D.Noon,0);TestFalse(TEXT("Pending action not discarded"),D.Discard.Contains(12));TestFalse(TEXT("Cannot counter without priority"),D.Play(2,17));TestEqual(TEXT("Outlawed round starts after the actor"),D.Priority,1);
    D.Play(1,16);TestFalse(TEXT("Invalid stack target rejected"),D.ChooseAction(1,999));D.ChooseAction(1,1);D.PassResponse(1);D.Play(2,17);D.ChooseAction(2,2);OneResolution(D);
    TestEqual(TEXT("Counter-counter leaves original"),D.Stack.Num(),1);TestTrue(TEXT("Only cancelled counter discarded"),D.Discard.Contains(16)&&D.Discard.Contains(17)&&!D.Discard.Contains(12));Settle(D);TestEqual(TEXT("Original now resolves"),D.Noon,1);TestTrue(TEXT("Counters conserve instances"),D.ConservesCards());
    // v0.8 golden rule: the owner cannot stack a second action before the first resolves.
    D=Fresh();Give(D,0,12);Give(D,0,52);Give(D,1,16);D.Play(0,12);TestFalse(TEXT("No stacking before resolution"),D.Play(0,52));D.Play(1,16);D.ChooseAction(1,1);Settle(D);
    TestTrue(TEXT("Outlawed cancels the single pending action"),D.Noon==0&&D.Phase==EHookDuelPhase::Attack);TestTrue(TEXT("Next action after resolution"),D.Play(0,52));Settle(D);TestEqual(TEXT("Second action resolves"),D.Snake,1);
    D=Fresh();Reveal(D,0);Give(D,1,56);Give(D,1,60);D.Play(1,56);TestFalse(TEXT("No defense stacking"),D.Play(1,60));Settle(D);D.Play(1,60);D.ChooseAction(1,2);Settle(D);FinishEffects(D);TestEqual(TEXT("Redirected bullet applies once"),D.Wounds[2],1);TestEqual(TEXT("Redirector unharmed"),D.Wounds[1],0);
    // A defensive Quick Draw is illegal; an attack card cannot be used in the reveal window.
    D=Fresh();Give(D,0,12);D.BeginShot(0);D.BulletReady(0);Give(D,1,32);TestFalse(TEXT("Attack action rejected during reveal"),D.Play(1,32));
    D=Fresh(2);D.Wounds[0]=4;D.Eliminate(0);D.Wounds[1]=3;D.Target=1;D.BulletType=3;D.Phase=EHookDuelPhase::Defense;D.Resolve(1);
    TestTrue(TEXT("Last living Bite recipient cannot stall an empty target choice"),D.Phase==EHookDuelPhase::Finished&&D.Winner==INDEX_NONE);
    D=Fresh();Reveal(D,0);D.Resolve(1);Give(D,1,28);Give(D,1,29);D.Play(1,28);TestFalse(TEXT("Second Payback cannot stack"),D.Play(1,29));Settle(D);TestFalse(TEXT("Second Payback rejected after first"),D.Play(1,29));
    TestEqual(TEXT("Pending Paybacks cannot bypass once-per-turn limit"),D.Effects.Num(),1);
    D.Continue(1);FinishEffects(D);TestEqual(TEXT("Duplicate Payback applies only one wound"),D.Wounds[0],1);
    D=Fresh(6);D.Frozen[5]=2;D.EndTurn();TestEqual(TEXT("Application turn counts toward freeze expiry"),D.Frozen[5],1);D.EndTurn();TestEqual(TEXT("Freeze expires after two other turns"),D.Frozen[5],0);
    D=Fresh(6);D.Frozen[1]=2;D.EndTurn();D.Continue(1);D.Continue(1);TestTrue(TEXT("Frozen owner draws and skips if their turn comes first"),D.Frozen[1]==0&&D.Phase==EHookDuelPhase::Result);
    D=Fresh();D.Primary=1;D.Target=2;D.BulletType=0;D.bPrimaryDirect=false;D.Phase=EHookDuelPhase::Defense;Give(D,2,60);D.Play(2,60);D.ChooseAction(2,1);Settle(D);FinishEffects(D);
    TestFalse(TEXT("Redirected additional target does not grant primary No Target"),D.NoTarget[1]);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookRulesV08,"HookOrCrook.Actions.RulebookV08",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookRulesV08::RunTest(const FString&)
{
    using namespace HookRulesTest;
    // Bullseyes in a duel: no extra target exists, so the initial bullet resolves once more against the target.
    auto D=Fresh(2);Give(D,0,0);TestTrue(TEXT("Duel Bullseyes playable"),D.Play(0,0));TestTrue(TEXT("Duel Bullseyes asks no target"),D.Phase==EHookDuelPhase::Response);
    Settle(D);TestEqual(TEXT("Duel repeat queued"),D.DuelRepeats,1);TestEqual(TEXT("Still one target"),D.Targets.Num(),1);
    Reveal(D,0);FinishEffects(D);TestEqual(TEXT("Duel bullet resolves twice"),D.Wounds[1],2);TestTrue(TEXT("Duel Bullseyes conserves cards"),D.ConservesCards());
    // No Target only blocks the primary choice, never extra targets or hand targets.
    D=Fresh();D.NoTarget[2]=true;Give(D,0,0);D.Play(0,0);TestTrue(TEXT("Bullseyes may add the No Target holder"),D.ChoiceOptions.Contains(2));D.CancelChoice(0);
    Give(D,2,57);TestTrue(TEXT("Hand actions may target the No Target holder"),D.ActionTargets(0,10).Contains(2));
    FHookLocalDuel N(1,3);N.NoTarget[1]=true;TestFalse(TEXT("No Target blocks primary with 3 alive"),N.LegalPrimary(0,1));
    N.Wounds[2]=4;N.Eliminate(2);TestTrue(TEXT("No Target ignored with 2 alive"),N.LegalPrimary(0,1));
    // One token per state: a new holder takes it from the previous one.
    D=Fresh();D.Poison[3]=true;D.NoTarget[3]=true;D.Primary=D.Target=1;D.bPrimaryDirect=true;D.BulletType=4;D.Phase=EHookDuelPhase::Defense;D.Resolve(1);
    TestTrue(TEXT("Poison token moves"),D.Poison[1]&&!D.Poison[3]);TestTrue(TEXT("No Target token moves"),D.NoTarget[1]&&!D.NoTarget[3]);
    D=Fresh();D.Frozen[3]=2;D.Primary=D.Target=1;D.BulletType=5;D.Phase=EHookDuelPhase::Defense;D.Resolve(1);
    TestTrue(TEXT("Frozen token moves"),D.Frozen[1]==2&&D.Frozen[3]==0);
    // Return to Sender goes back to whoever sent the effect: here the Switcheroo player, not the attacker.
    D=Fresh();Reveal(D,0);Give(D,1,60);D.Play(1,60);D.ChooseAction(1,2);Settle(D);D.Continue(2);
    Give(D,2,36);TestTrue(TEXT("RtS legal against redirector"),D.Play(2,36));Settle(D);
    TestEqual(TEXT("RtS returns to redirector"),D.Target,1);FinishEffects(D);
    TestEqual(TEXT("Redirector takes the hit"),D.Wounds[1],1);TestEqual(TEXT("Attacker untouched"),D.Wounds[0],0);TestEqual(TEXT("RtS player untouched"),D.Wounds[2],0);
    // Bite the Dust secondary: the sender is the player who chose the target.
    D=Fresh();D.Primary=D.Target=1;D.bPrimaryDirect=true;D.BulletType=3;D.Phase=EHookDuelPhase::Defense;D.Resolve(1);
    TestTrue(TEXT("Bite chooser picks"),D.Phase==EHookDuelPhase::BiteTarget);D.ChooseTarget(1,2);D.Continue(2);
    Give(D,2,37);TestTrue(TEXT("RtS legal on Bite damage"),D.Play(2,37));Settle(D);TestEqual(TEXT("Bite RtS returns to chooser"),D.Target,1);
    return true;
}
#endif
#include "LocalDuelState.h"
#include "UiAdvancePolicy.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
namespace SleightDefenseTest
{
void Give(FHookLocalDuel& D,int32 P,int32 Id)
{D.Draw.Remove(Id);D.Discard.Remove(Id);for(int32 I=0;I<D.PlayerCount;++I)D.Hands[I].Remove(Id);D.Hands[P].Add(Id);}
void Settle(FHookLocalDuel& D)
{for(int32 I=0;I<100&&D.Phase==EHookDuelPhase::Response;++I)D.PassResponse(D.DecisionPlayer());}
void Setup(FHookLocalDuel& D,FHookBulletDeckState& B,int32 Bottom=5)
{
    for(int32 I=0;I<D.PlayerCount;++I){D.Draw.Append(D.Hands[I]);D.Hands[I].Reset();}
    B.DrawPile.Remove(0);B.DrawPile.Remove(Bottom);B.DrawPile.Insert(Bottom,0);B.Current=0;B.Discard={0};D.Bullets=&B;
    D.Continue(0);D.ChooseTarget(0,1);D.BeginShot(0);D.BulletReady(0);
    while(D.Phase==EHookDuelPhase::RevealResponse)D.Continue(D.DecisionPlayer());
    D.Continue(1);Give(D,1,48);
}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookSleightDefense,"HookOrCrook.Actions.SleightDuringDefense",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookSleightDefense::RunTest(const FString&)
{
    using namespace SleightDefenseTest;
    FHookLocalDuel D(42,4,2);FHookBulletDeckState B(3);Setup(D,B);
    Give(D,1,56);Give(D,1,4);D.Wounds[1]=1;
    TestTrue(TEXT("Shield playable"),D.Play(1,56));Settle(D);
    TestTrue(TEXT("Quick healing after shield"),D.Play(1,4));Settle(D);
    TestTrue(TEXT("Sleight after two resolved actions"),D.Play(1,48));Settle(D);
    TestTrue(TEXT("Defender retains control"),D.Phase==EHookDuelPhase::Defense&&D.DecisionPlayer()==1);
    TestEqual(TEXT("Bottom bullet replaces normal with piercing"),D.BulletType,1);
    TestEqual(TEXT("Old bullet is bottom"),B.DrawPile[0],0);
    TestTrue(TEXT("Physical discard updated"),B.Discard.Contains(5)&&!B.Discard.Contains(0));
    TestTrue(TEXT("Completed shield remains active"),D.Shield[1]);
    D.Resolve(1);TestEqual(TEXT("New piercing bullet bypasses normal shield"),D.Wounds[1],1);
    TestTrue(TEXT("Actions conserved"),D.ConservesCards());
    TestEqual(TEXT("All bullets conserved"),B.DrawPile.Num()+B.Discard.Num(),14);
    Give(D,1,49);TestFalse(TEXT("Cannot undo resolved damage"),D.Play(1,49));

    D=FHookLocalDuel(42,4,2);B=FHookBulletDeckState(3);Setup(D,B,11);
    D.Effects.Add({2,0,0});D.Wounds[3]=1;
    D.Play(1,48);Settle(D);D.Resolve(1);D.Continue(2);D.Resolve(2);
    TestEqual(TEXT("Current recipient uses Miss"),D.Wounds[1],0);
    TestEqual(TEXT("Queued recipient also uses Miss"),D.Wounds[2],0);
    TestEqual(TEXT("Completed wounds not undone"),D.Wounds[3],1);

    D=FHookLocalDuel(42,4,2);B=FHookBulletDeckState(3);Setup(D,B);
    Give(D,2,16);D.Play(1,48);D.PassResponse(1);D.Play(2,16);D.ChooseAction(2,D.Stack[0].Serial);Settle(D);
    TestEqual(TEXT("Outlawed prevents swap"),B.Current,0);
    TestTrue(TEXT("Cancelled swap returns to defense"),D.Phase==EHookDuelPhase::Defense);
    TestTrue(TEXT("Cancelled actions conserved"),D.ConservesCards());

    D=FHookLocalDuel(42,4,2);B=FHookBulletDeckState(3);Setup(D,B,6);
    D.Frozen[2]=2;D.Noon=2;D.Snake=2;D.Effects.Add({3,0,0});
    D.Play(1,48);Settle(D);
    TestTrue(TEXT("Swapping into the explosion reopens the reveal window"),D.Phase==EHookDuelPhase::RevealResponse&&D.RevealPlayer()==1&&D.Blasts==0&&D.Effects.IsEmpty()&&D.Stack.IsEmpty()&&D.Targets.Contains(1)&&D.Targets.Contains(3));
    while(D.Phase==EHookDuelPhase::RevealResponse)D.Continue(D.DecisionPlayer());
    TestTrue(TEXT("Explosion keeps pending effects"),D.Blasts==1&&D.Noon==2&&D.Phase==EHookDuelPhase::Retaliation);
    TestEqual(TEXT("Explosion hits all nonfrozen players once"),D.Wounds[0]+D.Wounds[1]+D.Wounds[3],3);
    TestEqual(TEXT("Frozen protected"),D.Wounds[2],0);
    TestTrue(TEXT("Explosion preserves action instances"),D.ConservesCards());

    D=FHookLocalDuel(42,4,2);B=FHookBulletDeckState(3);Setup(D,B);
    D.bSecondary=true;TestFalse(TEXT("Cannot swap secondary damage"),D.Play(1,48));D.bSecondary=false;
    D.bSnakeDamage=true;TestFalse(TEXT("Cannot swap Snakebite damage"),D.Play(1,48));D.bSnakeDamage=false;
    TestFalse(TEXT("Wrong player cannot play"),D.Play(0,48));
    B.DrawPile.Reset();TestFalse(TEXT("No replacement rejects safely"),D.Play(1,48));
    B.Discard.Add(11);TestTrue(TEXT("Empty deck can recycle older discard"),D.Play(1,48));Settle(D);
    TestEqual(TEXT("Recycled replacement resolves"),B.Current,11);
    // 21/12/2026: la defensa sigue sola solo si no queda ninguna carta jugable.
    {bool AnyLegal=false;for(int32 Id:D.Hands[1])AnyLegal|=D.CardReason(1,Id).IsEmpty();
     if(AnyLegal)TestFalse(TEXT("Human defense waits while a card is playable"),FHookUiAdvancePolicy::CanAdvance(D,1,false));}
    return true;
}
#endif


#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookWindowAudit,"HookOrCrook.Actions.WindowEligibilityAudit",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookWindowAudit::RunTest(const FString&)
{
    using namespace HookRulesTest;
    auto D=Fresh();FHookBulletDeckState B(3);D.Bullets=&B;
    B.DrawPile.Remove(0);B.Current=0;B.Discard={0};
    // All seventeen action types use the same legality gate as hand highlighting and buttons.
    for(int32 T=0;T<17;++T)Give(D,1,T*4);
    D.Active=0;D.Primary=D.Target=1;D.Targets={1};D.Wounds[1]=1;
    D.Phase=EHookDuelPhase::Defense;D.BulletType=0;
    Give(D,2,57); // Eligible hand target for Peek and Negotiation.
    const TSet<int32> Defense{1,2,5,6,9,10,11,12,14,15,16};
    for(int32 T=0;T<17;++T)TestEqual(*FString::Printf(TEXT("Defense legality type %d"),T),D.CardReason(1,T*4).IsEmpty(),Defense.Contains(T));
    D.Phase=EHookDuelPhase::RevealResponse;D.RevealIndex=0;
    const TSet<int32> Quick{1,2,12};
    for(int32 T=0;T<17;++T)TestEqual(*FString::Printf(TEXT("Reveal legality type %d"),T),D.CardReason(1,T*4).IsEmpty(),Quick.Contains(T));
    D.Phase=EHookDuelPhase::GlobalResponse;
    for(int32 T=0;T<17;++T)TestEqual(*FString::Printf(TEXT("Global legality type %d"),T),D.CardReason(1,T*4).IsEmpty(),T==1||T==2);
    D.Phase=EHookDuelPhase::Retaliation;
    for(int32 T=0;T<17;++T)TestEqual(*FString::Printf(TEXT("After damage legality type %d"),T),D.CardReason(1,T*4).IsEmpty(),T==1||T==2||T==7);
    D.Phase=EHookDuelPhase::Attack;D.Active=1;
    const TSet<int32> Attack{0,1,2,3,6,8,10,11,13,16};
    for(int32 T=0;T<17;++T)TestEqual(*FString::Printf(TEXT("Attack legality type %d"),T),D.CardReason(1,T*4).IsEmpty(),Attack.Contains(T));

    // v0.8 golden rule: while an action awaits its Outlawed check, only Outlawed is legal.
    D=Fresh();Give(D,0,12);Give(D,1,4);Give(D,1,8);Give(D,1,16);Give(D,1,44);D.Wounds[1]=1;
    D.Play(0,12);
    TestFalse(TEXT("No healing during the Outlawed check"),D.CardReason(1,4).IsEmpty());
    TestFalse(TEXT("No Guns Down during the Outlawed check"),D.CardReason(1,8).IsEmpty());
    TestTrue(TEXT("Other player can cancel action"),D.CardReason(1,16).IsEmpty());
    TestFalse(TEXT("Other player cannot use attack-defense utility"),D.CardReason(1,44).IsEmpty());
    Settle(D);
    TestTrue(TEXT("Original attack resumes"),D.Phase==EHookDuelPhase::Attack&&D.DecisionPlayer()==0&&D.Noon==1);
    TestTrue(TEXT("Response conserves actions"),D.ConservesCards());

    // Guns Down completes each private discard then resumes the same defense and target.
    D=Fresh();D.Bullets=&B;Reveal(D,0);Give(D,1,8);
    TestTrue(TEXT("Guns Down during defense"),D.Play(1,8));
    Settle(D);
    TestTrue(TEXT("Guns returns to defense"),D.Phase==EHookDuelPhase::Defense&&D.Target==1&&D.DecisionPlayer()==1);
    TestTrue(TEXT("Guns defense conserves actions"),D.ConservesCards());

    // Every living player gets a quick pause at reveal; effects stay primary-first clockwise.
    D=Fresh(4);D.Primary=D.Target=2;D.Targets={2,1,3};D.Wounds[3]=4;D.Eliminate(3);
    D.BeginShot(0);D.BulletReady(0);TArray<int32> Responders;
    while(D.Phase==EHookDuelPhase::RevealResponse){Responders.Add(D.DecisionPlayer());D.Continue(D.DecisionPlayer());}
    TestTrue(TEXT("Living quick priority clockwise from primary"),Responders==TArray<int32>({2,0,1}));
    TestEqual(TEXT("Primary defends first"),D.Target,2);
    D.Continue(2);D.Resolve(2);FinishEffects(D);
    TestEqual(TEXT("Primary hit exactly once"),D.Wounds[2],1);
    TestEqual(TEXT("Other target hit exactly once"),D.Wounds[1],1);
    TestEqual(TEXT("Quick responder not made a target"),D.Wounds[0],0);
    return true;
}
#endif

// Rulebook v0.8 audit (08/12/2026): one automation test per corrected difference.
#include "LocalDuelState.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
namespace HookAuditTest
{
void Give(FHookLocalDuel& D,int32 P,int32 Id)
{D.Draw.Remove(Id);D.Discard.Remove(Id);for(int32 I=0;I<D.PlayerCount;++I)D.Hands[I].Remove(Id);D.Hands[P].Add(Id);}
FHookLocalDuel Fresh(int32 Players=4)
{FHookLocalDuel D(42,Players,2);for(int32 I=0;I<Players;++I){D.Draw.Append(D.Hands[I]);D.Hands[I].Reset();}D.Continue(0);D.ChooseTarget(0,1);return D;}
void Settle(FHookLocalDuel& D)
{for(int32 I=0;I<200&&(D.Phase==EHookDuelPhase::Response||D.Phase==EHookDuelPhase::ActionChoice);++I)D.Continue(D.DecisionPlayer());}
void Reveal(FHookLocalDuel& D,int32 Type)
{D.BeginShot(0);D.BulletReady(Type);while(D.Phase==EHookDuelPhase::RevealResponse)D.Continue(D.DecisionPlayer());if(D.Phase==EHookDuelPhase::AwaitDefense)D.Continue(D.DecisionPlayer());}
void FinishEffects(FHookLocalDuel& D)
{for(int32 I=0;I<100;++I){int32 P=D.DecisionPlayer();if(D.Phase==EHookDuelPhase::Defense)D.Resolve(P);else if(D.Phase==EHookDuelPhase::AwaitDefense||D.Phase==EHookDuelPhase::Retaliation||D.Phase==EHookDuelPhase::GlobalResponse)D.Continue(P);else break;}}
}

// 1. Winner check before High Noon extra bullets.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookAuditHighNoonVictory,"HookOrCrook.Actions.V08Audit.HighNoonChecksWinner",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookAuditHighNoonVictory::RunTest(const FString&)
{
    using namespace HookAuditTest;
    // The active player was added as a target (as with Trick Shot) and dies to the initial bullet.
    auto D=Fresh(2);D.Noon=1;D.Wounds[0]=3;D.Targets={1,0};
    Reveal(D,0);FinishEffects(D);
    TestFalse(TEXT("Active player eliminated"),D.Alive(0));
    TestTrue(TEXT("Game ends instead of an extra shot"),D.Phase==EHookDuelPhase::Finished);
    TestEqual(TEXT("Primary wins"),D.Winner,1);
    TestFalse(TEXT("Eliminated player cannot fire the extra bullet"),D.BeginShot(0));
    // Control: when the game continues, High Noon still asks for the extra bullet.
    D=Fresh(3);D.Noon=1;Reveal(D,0);FinishEffects(D);
    TestTrue(TEXT("Extra bullet still offered while the game continues"),D.Phase==EHookDuelPhase::ExtraShot);
    return true;
}

// 2. Golden rule: during the Outlawed check only Outlawed is legal; the round starts after the last actor and ends with them.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookAuditGoldenRule,"HookOrCrook.Actions.V08Audit.GoldenRuleOutlawedOnly",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookAuditGoldenRule::RunTest(const FString&)
{
    using namespace HookAuditTest;
    auto D=Fresh();Give(D,0,12);Give(D,0,52);Give(D,1,4);Give(D,1,8);Give(D,2,16);D.Wounds[1]=1;
    D.Play(0,12);
    TestTrue(TEXT("Response opened"),D.Phase==EHookDuelPhase::Response);
    TestFalse(TEXT("Owner cannot stack another attack card"),D.Play(0,52));
    TestFalse(TEXT("Quick heal not legal during the check"),D.Play(1,4));
    TestFalse(TEXT("Guns Down not legal during the check"),D.Play(1,8));
    TArray<int32> Order;
    for(int32 I=0;I<8&&D.Phase==EHookDuelPhase::Response;++I){Order.Add(D.DecisionPlayer());D.PassResponse(D.DecisionPlayer());}
    TestTrue(TEXT("Round starts after the actor and ends with them"),Order==TArray<int32>({1,2,3,0}));
    TestEqual(TEXT("Action resolves after the round"),D.Noon,1);
    // An Outlawed opens a new round starting after its player.
    D=Fresh();Give(D,0,12);Give(D,2,16);D.Play(0,12);D.PassResponse(1);
    TestTrue(TEXT("Outlawed legal in its turn"),D.Play(2,16));D.ChooseAction(2,D.Stack[0].Serial);
    Order.Reset();
    for(int32 I=0;I<8&&D.Phase==EHookDuelPhase::Response&&D.Stack.Num()==2;++I){Order.Add(D.DecisionPlayer());D.PassResponse(D.DecisionPlayer());}
    TestTrue(TEXT("Counter round starts after the Outlawed player"),Order==TArray<int32>({3,0,1,2}));
    Settle(D);TestEqual(TEXT("Original action cancelled"),D.Noon,0);TestTrue(TEXT("Cards conserved"),D.ConservesCards());
    return true;
}

// 3. Sleight of Hand only before any target has resolved the revealed bullet.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookAuditSleight,"HookOrCrook.Actions.V08Audit.SleightOnlyBeforeResolution",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookAuditSleight::RunTest(const FString&)
{
    using namespace HookAuditTest;
    FHookBulletDeckState B(3);B.DrawPile.Remove(0);B.Current=0;B.Discard={0};
    auto D=Fresh();D.Bullets=&B;Give(D,0,0);D.Play(0,0);D.ChooseAction(0,2);Settle(D);
    Reveal(D,7);
    Give(D,1,48);Give(D,2,49);
    TestTrue(TEXT("First defender may still swap"),D.CardReason(1,48).IsEmpty());
    D.Resolve(1);
    TestTrue(TEXT("Second target now defends"),D.Phase==EHookDuelPhase::AwaitDefense&&D.Target==2);D.Continue(2);
    TestFalse(TEXT("No swap after another target resolved"),D.CardReason(2,49).IsEmpty());
    TestFalse(TEXT("Card text no longer mentions defense"),FString(FHookActionCardInfo::ForId(48).Effect).Contains(TEXT("durante tu defensa")));
    return true;
}

// 4. Defensive Trick Shot: new targets queue after waiting ones, clockwise from the primary, never re-adding recipients.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookAuditTrickShot,"HookOrCrook.Actions.V08Audit.TrickShotOrderAndRecipients",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookAuditTrickShot::RunTest(const FString&)
{
    using namespace HookAuditTest;
    bool SawRulebookExample=false,SawEligibleAdded=false;
    for(int32 Seed=1;Seed<=60;++Seed)
    {
        // Rulebook example: B(1) is primary and defending, C(2) waits; D(3) and A(0) succeed -> order C, D, A.
        auto D=Fresh();Give(D,0,0);D.Play(0,0);D.ChooseAction(0,2);Settle(D);Reveal(D,7);
        Give(D,1,64);D.Random.Initialize(Seed);D.Play(1,64);Settle(D);
        TArray<int32> Queue;for(const auto& E:D.Effects)if(E.Kind==0)Queue.Add(E.Player);
        TestTrue(TEXT("Waiting target stays first"),!Queue.IsEmpty()&&Queue[0]==2);
        TestFalse(TEXT("Current defender is not re-added"),Queue.Contains(1));
        for(int32 I=1;I<Queue.Num();++I)TestTrue(TEXT("New targets clockwise from primary"),(Queue[I-1]-1+4)%4<(Queue[I]-1+4)%4);
        if(Queue==TArray<int32>({2,3,0}))SawRulebookExample=true;
        // A redirected recipient (Switcheroo to 3) never becomes a target of the same bullet again.
        D=Fresh();Give(D,0,0);D.Play(0,0);D.ChooseAction(0,2);Settle(D);Reveal(D,7);
        Give(D,1,60);D.Play(1,60);D.ChooseAction(1,3);Settle(D);D.Continue(3);D.Resolve(3);
        if(!(D.Phase==EHookDuelPhase::AwaitDefense&&D.Target==2)){AddError(TEXT("Second target should defend after redirect"));return false;}
        D.Continue(2);Give(D,2,65);D.Random.Initialize(Seed);D.Play(2,65);Settle(D);
        for(const auto& E:D.Effects)
        {
            TestFalse(TEXT("Redirect recipient not re-added"),E.Player==3);
            TestFalse(TEXT("Resolving player not re-added"),E.Player==2);
            TestFalse(TEXT("Already targeted player not re-added"),E.Player==1);
            if(E.Player==0)SawEligibleAdded=true;
        }
    }
    TestTrue(TEXT("Some seed reproduces the rulebook order C, D, A"),SawRulebookExample);
    TestTrue(TEXT("Eligible player can still be added"),SawEligibleAdded);
    return true;
}

// 5. Guns Down starts with its player and continues clockwise.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookAuditGunsDown,"HookOrCrook.Actions.V08Audit.GunsDownStartsWithActor",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookAuditGunsDown::RunTest(const FString&)
{
    using namespace HookAuditTest;
    auto D=Fresh();Give(D,0,57);Give(D,1,58);Give(D,2,8);Give(D,2,9);Give(D,3,59);
    D.BeginShot(0);D.BulletReady(7);
    TestEqual(TEXT("Reveal pause starts at primary"),D.DecisionPlayer(),1);D.Continue(1);
    TestTrue(TEXT("Guns Down in player 2's reveal pause"),D.Play(2,8));
    for(int32 I=0;I<8&&D.Phase==EHookDuelPhase::Response;++I)D.PassResponse(D.DecisionPlayer());
    TArray<int32> Order;
    for(int32 I=0;I<8&&D.Phase==EHookDuelPhase::ActionChoice;++I){Order.Add(D.ChoiceActor);D.ChooseAction(D.ChoiceActor,INDEX_NONE);}
    TestTrue(TEXT("Order 2, 3, 0, 1"),Order==TArray<int32>({2,3,0,1}));
    TestTrue(TEXT("Guns Down conserves cards"),D.ConservesCards());
    return true;
}

// 6. No Target only exists with 3+ living players.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookAuditNoTarget,"HookOrCrook.Actions.V08Audit.NoTargetNeedsThreePlayers",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookAuditNoTarget::RunTest(const FString&)
{
    using namespace HookAuditTest;
    auto D=Fresh(2);Reveal(D,0);FinishEffects(D);
    TestEqual(TEXT("Duel primary hit"),D.Wounds[1],1);
    TestFalse(TEXT("No Target not gained in a duel"),D.NoTarget[1]);
    D=Fresh(3);Reveal(D,0);FinishEffects(D);
    TestTrue(TEXT("No Target gained with 3 alive"),D.NoTarget[1]);
    D.Wounds[2]=4;D.Eliminate(2);
    TestFalse(TEXT("Token returns to supply when 2 remain"),D.NoTarget[1]);
    return true;
}

// 8. Return to Sender before the reveal keeps the previous primary as a target (user decision 08/12/2026).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookAuditReturnKeepsPrimary,"HookOrCrook.Actions.V08Audit.ReturnToSenderKeepsOldPrimary",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookAuditReturnKeepsPrimary::RunTest(const FString&)
{
    using namespace HookAuditTest;
    auto D=Fresh();Give(D,0,36);TestTrue(TEXT("RtS legal before reveal"),D.Play(0,36));Settle(D);
    TestEqual(TEXT("Active player becomes primary"),D.Primary,0);
    TestTrue(TEXT("Previous primary is still a target"),D.Targets.Contains(1)&&D.Targets.Contains(0));
    Reveal(D,0);
    TestEqual(TEXT("New primary resolves first"),D.Target,0);
    FinishEffects(D);
    TestEqual(TEXT("New primary hit once"),D.Wounds[0],1);
    TestEqual(TEXT("Previous primary hit once"),D.Wounds[1],1);
    TestFalse(TEXT("Previous primary gains no No Target"),D.NoTarget[1]);
    TestTrue(TEXT("Cards conserved"),D.ConservesCards());
    return true;
}

// 7. Return to Sender card text.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookAuditReturnText,"HookOrCrook.Actions.V08Audit.ReturnToSenderText",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookAuditReturnText::RunTest(const FString&)
{
    const FString Text=FHookActionCardInfo::ForId(36).Effect;
    TestTrue(TEXT("Becomes primary and keeps other targets"),Text.Contains(TEXT("en el objetivo principal; conserva los dem")));
    TestTrue(TEXT("Defense returns pending effect"),Text.Contains(TEXT("devuelve tu efecto pendiente a quien te lo envi")));
    TestFalse(TEXT("Old wording removed"),Text.Contains(TEXT("jugador activo")));
    return true;
}
#endif
