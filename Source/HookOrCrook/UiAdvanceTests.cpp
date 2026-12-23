#include "UiAdvancePolicy.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookUiAdvanceTest,"HookOrCrook.UI.SafeAssistedAdvance",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookUiAdvanceTest::RunTest(const FString&)
{
    FHookLocalDuel D(42,4);FHookBulletDeckState Bullets;D.Bullets=&Bullets;
    D.Phase=EHookDuelPhase::Response;D.Priority=0;D.WindowOwner=1;D.WindowPhase=EHookDuelPhase::Attack;D.Stack={{1,1,12,{},0}};D.Hands[0]={56};
    TestTrue(TEXT("No legal response may pass"),FHookUiAdvancePolicy::CanAdvance(D,0,false));
    TestFalse(TEXT("Manual control always holds"),FHookUiAdvancePolicy::CanAdvance(D,0,true));
    D.Hands[0].Add(16);TestFalse(TEXT("Outlawed preserves priority"),FHookUiAdvancePolicy::CanAdvance(D,0,false));
    // v0.8 golden rule: during the Outlawed check attack cards wait, so only Outlawed keeps priority.
    D.Hands[0]={12};D.WindowOwner=0;TestTrue(TEXT("Own response holds no legal attack action"),FHookUiAdvancePolicy::CanAdvance(D,0,false));
    D.Hands[0].Reset();D.Target=0;D.Active=0;
    for(auto Phase:{EHookDuelPhase::Revealing,EHookDuelPhase::BiteTarget,EHookDuelPhase::DiscardChoice,EHookDuelPhase::ActionChoice,EHookDuelPhase::ExtraShot,EHookDuelPhase::Finished})
    {D.Phase=Phase;TestFalse(TEXT("Explicit decisions cannot be automated even with an empty hand"),FHookUiAdvancePolicy::CanAdvance(D,0,false));}
    // Pasos con una sola salida: con la mano vacía siguen solos.
    for(auto Phase:{EHookDuelPhase::AwaitTurn,EHookDuelPhase::StartStates,EHookDuelPhase::Attack,EHookDuelPhase::Defense,EHookDuelPhase::Result})
    {D.Phase=Phase;TestTrue(TEXT("Single-outcome step advances with no playable card"),FHookUiAdvancePolicy::CanAdvance(D,0,false));}
    D.Targets={0};D.RevealIndex=0;D.BulletType=0;D.bPaybackUsed=false;
    Bullets.DrawPile.Remove(0);Bullets.Current=0;Bullets.Discard={0}; // A real revealed bullet is required for Sleight.
    for(auto Phase:{EHookDuelPhase::Response,EHookDuelPhase::RevealResponse,EHookDuelPhase::Retaliation,EHookDuelPhase::GlobalResponse})
    {
        D.Phase=Phase;
        for(int32 Type=0;Type<17;++Type)
        {D.Hands[0]={Type*4};if(D.CardReason(0,Type*4).IsEmpty())TestFalse(TEXT("Every legal card blocks automatic advancement"),FHookUiAdvancePolicy::CanAdvance(D,0,false));}
    }
    D.Phase=EHookDuelPhase::Retaliation;D.Hands[0]={28};TestFalse(TEXT("Payback opportunity retained"),FHookUiAdvancePolicy::CanAdvance(D,0,false));
    D.Phase=EHookDuelPhase::RevealResponse;D.Hands[0]={48};TestFalse(TEXT("Sleight opportunity retained"),FHookUiAdvancePolicy::CanAdvance(D,0,false));
    D.Hands[0]={4};D.Wounds[0]=1;TestFalse(TEXT("Remedy opportunity retained"),FHookUiAdvancePolicy::CanAdvance(D,0,false));
    D.Phase=EHookDuelPhase::AwaitDefense;TestTrue(TEXT("Preparation has no playable action and may advance"),FHookUiAdvancePolicy::CanAdvance(D,0,false));
    D.Target=1;TestFalse(TEXT("Cannot advance another player"),FHookUiAdvancePolicy::CanAdvance(D,0,false));
    return true;
}
#endif

