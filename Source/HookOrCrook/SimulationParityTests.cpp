#include "SimulationMatchRunner.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookSimulationContract,"HookOrCrook.Simulation.PythonContract",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookSimulationContract::RunTest(const FString&)
{
    FString Data;const FString Path=FPaths::ProjectDir()/TEXT("Tests/Simulation/contract.csv");
    if(!FFileHelper::LoadFileToString(Data,*Path)){AddError(TEXT("Missing generated Python simulation contract"));return false;}
    TArray<FString> Lines;Data.ParseIntoArrayLines(Lines);int32 Cases=0;
    for(int32 I=1;I<Lines.Num();++I)
    {
        TArray<FString> V;Lines[I].ParseIntoArray(V,TEXT(","));if(V.Num()<3){AddError(TEXT("Malformed contract row"));return false;}
        auto N=[&](int32 J){return V.IsValidIndex(J)?FCString::Atoi(*V[J]):0;};const FString Label=FString::Printf(TEXT("Python contract row %d"),I);
        if(V[0]==TEXT("inventory"))
        {FHookLocalDuel D(1,N(1));int32 Total=D.Draw.Num(),Payback=0;for(int32 Id:D.Draw)Payback+=Id/4==7;for(int32 P=0;P<D.PlayerCount;++P){Total+=D.Hands[P].Num();for(int32 Id:D.Hands[P])Payback+=Id/4==7;TestEqual(*Label,D.Hands[P].Num(),N(3));}TestEqual(*Label,Payback,N(2));TestEqual(*Label,Total,N(4));FHookBulletDeckState B;TestEqual(*Label,B.DrawPile.Num(),N(5));}
        else if(V[0]==TEXT("keep"))
        {FHookLocalDuel D;D.Hands[0].SetNum(N(2));D.Wounds[0]=N(3);D.Poison[0]=N(4)!=0;D.Frozen[0]=N(5);TestTrue(*Label,FMath::IsNearlyEqual(D.KeepValue(0,N(1)*4),FCString::Atof(*V[6]),.001f));}
        else if(V[0]==TEXT("poison_policy"))
        {FHookLocalDuel D;D.Wounds[0]=N(1);D.Poison[0]=true;int32 Before=D.Hands[0].Num();D.Continue(0);D.Continue(0);D.BotChoice(0);TestEqual(*Label,D.Hands[0].Num()-Before,N(2));}
        else if(V[0]==TEXT("guns_policy"))
        {FHookLocalDuel D;D.Hands[0].Reset();for(int32 J=0;J<N(1);++J)D.Hands[0].Add(J);D.GunsIndex=0;D.GunsDraw=0;D.ChoiceRemaining=2;D.GunsActor=0;D.OpenChoice(FHookLocalDuel::EChoice::GunsDiscard,0,TEXT("test"),D.Hands[0],true);int32 Chosen=0;while(D.Phase==EHookDuelPhase::ActionChoice&&D.ChoiceActor==0){int32 Prev=D.PublicDiscards.Num();D.BotChoice(0);Chosen+=D.PublicDiscards.Num()-Prev;}TestEqual(*Label,Chosen,N(2));}
        else if(V[0]==TEXT("freeze"))
        {FHookLocalDuel D(1,4);D.Frozen[2]=2;for(int32 J=0;J<N(1);++J)D.EndTurn();TestEqual(*Label,D.Frozen[2]>0,N(2)!=0);}
        else {AddError(TEXT("Unknown simulation contract case"));return false;}
        ++Cases;
    }
    TestEqual(TEXT("All generated cases loaded"),Cases,225);return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookSimulationPolicies,"HookOrCrook.Simulation.PoliciesPrivacyAndReplay",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookSimulationPolicies::RunTest(const FString&)
{
    FHookLocalDuel A(123,4,2);A.Continue(0);A.ChooseTarget(0,1);A.Hands[0]={4,36,40,44,56};A.Wounds[0]=2;
    TestEqual(TEXT("Discard protects useful Remedy"),A.LeastValuable(0,A.Hands[0]),40);
    const int32 RulesRng=A.Random.GetCurrentSeed();A.BotCard(0);TestEqual(TEXT("Bot deliberation does not reroll game randomness"),A.Random.GetCurrentSeed(),RulesRng);
    FHookLocalDuel B=A;for(int32 P=1;P<4;++P)for(int32& Id:B.Hands[P])Id=(Id+28)%68;
    for(int32 I=0;I<30;++I)TestEqual(TEXT("Hidden hand identities cannot alter bot decision"),A.BotCard(0),B.BotCard(0));
    A.Hands[0]={36};A.KnownTopBullet[0]=INDEX_NONE;TestEqual(TEXT("Bot cannot anticipate hidden next bullet"),A.BotCard(0),INDEX_NONE);
    A.KnownTopBullet[0]=12;TestEqual(TEXT("Explicitly known Reload can be returned to self"),A.BotCard(0),36);
    A.Hands[0]={40};A.ChoiceCard=40;A.Hands[1]={1};A.Hands[2]={4,5,6,7};A.Hands[3]={2,3};
    TestEqual(TEXT("Hand target uses public count"),A.PreferredTarget(0,{1,2,3},true),2);
    A.NoTarget[1]=true;TestTrue(TEXT("No Target does not prevent redirection"),A.ActionTargets(0,15).Contains(1));TestTrue(TEXT("v0.8: No Target does not prevent hand targeting"),A.ActionTargets(0,10).Contains(1));
    const auto R=FHookSimulationRun::Run(1005,6,2,4,true,true),S=FHookSimulationRun::Run(1005,6,2,4,true,true);
    TestTrue(TEXT("Same seed and commands reproduce full trace"),R.Finished&&S.Finished&&R.Trace==S.Trace&&R.Winner==S.Winner&&R.Turns==S.Turns);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHookSimulationBalance,"HookOrCrook.Simulation.BalanceCohorts",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHookSimulationBalance::RunTest(const FString&)
{
    int32 Games=20;FParse::Value(FCommandLine::Get(),TEXT("HookBalanceGames="),Games);Games=FMath::Clamp(Games,1,5000);
    const FString Directory=FPaths::ProjectSavedDir()/TEXT("Simulation");IFileManager::Get().MakeDirectory(*Directory,true);
    FString Csv=TEXT("players,difficulty,mixed,seed,starting_seat,winner,end_reason,turns,steps,draws,damage,recycles,first_elimination_turn");
    for(int32 I=0;I<17;++I)Csv+=FString::Printf(TEXT(",played_%d,resolved_%d,canceled_%d"),I,I,I);Csv+=TEXT("\n");
    int32 Completed=0;
    for(int32 Count=2;Count<=6;++Count)for(int32 Level=0;Level<3;++Level)for(int32 Mixed=0;Mixed<2;++Mixed)for(int32 I=0;I<Games;++I)
    {
        const int32 Seed=20261005+I,Start=I%Count;auto R=FHookSimulationRun::Run(Seed,Count,Level,Start,Mixed!=0,I==0&&Count==6&&Level==2&&Mixed==1);
        if(!R.Finished||!R.Conserved||R.Stalled)
        {auto Failure=FHookSimulationRun::Run(Seed,Count,Level,Start,Mixed!=0,true);FFileHelper::SaveStringToFile(Failure.Trace,*(Directory/TEXT("failure_trace.csv")));AddError(FString::Printf(TEXT("Simulation failed: seed=%d count=%d level=%d mixed=%d steps=%d turn=%d conserved=%d stalled=%d"),Seed,Count,Level,Mixed,R.Steps,R.Turns,R.Conserved,R.Stalled));return false;}
        if(!R.Trace.IsEmpty())FFileHelper::SaveStringToFile(R.Trace,*(Directory/TEXT("sample_trace.csv")));
        Csv+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d"),Count,Level,Mixed,Seed,Start,R.Winner,R.Winner<0?TEXT("simultaneous_elimination"):TEXT("last_player_standing"),R.Turns,R.Steps,R.Draws,R.Damage,R.Recycles,R.FirstElimination);
        for(int32 J=0;J<17;++J)Csv+=FString::Printf(TEXT(",%d,%d,%d"),R.Plays[J],R.Resolved[J],R.Canceled[J]);Csv+=TEXT("\n");++Completed;
    }
    TestTrue(TEXT("Balance results saved"),FFileHelper::SaveStringToFile(Csv,*(Directory/TEXT("unreal_matches.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
    AddInfo(FString::Printf(TEXT("%d complete games; card conservation checked after every decision. Report: %s"),Completed,*(Directory/TEXT("unreal_matches.csv"))));return true;
}
#endif
