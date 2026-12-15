#pragma once
#include "LocalDuelState.h"
// Headless driver uses the same public decisions as LocalDuelUi; never a second rules engine.
struct FHookSimulationRun
{
    int32 Steps=0,Winner=-1,Turns=0,Draws=0,Damage=0,Recycles=0,FirstElimination=0;
    int32 Plays[17]={},Resolved[17]={},Canceled[17]={};
    bool Finished=false,Conserved=true,Stalled=false;
    FString Trace;
    static FHookSimulationRun Run(int32 Seed,int32 Count,int32 Level,int32 Start,bool Mixed,bool Record=false)
    {
        FHookSimulationRun R;FHookLocalDuel D(Seed,Count,Level,Start);FHookBulletDeckState B(Seed^65537);D.Bullets=&B;
        for(int32 P=0;P<Count;++P)D.BotProfiles[P]=Mixed?(P+Seed%5)%5:0;
        if(Record)R.Trace=FString::Printf(TEXT("seed=%d players=%d difficulty=%d starting_seat=%d mixed=%d\nstep,turn,phase,actor,command,value\n"),Seed,Count,Level,Start,Mixed);
        while(D.Phase!=EHookDuelPhase::Finished&&R.Steps<20000&&D.Turn<=500)
        {
            const int32 Actor=D.DecisionPlayer(),Phase=int32(D.Phase),Turn=D.Turn;int32 Value=D.BotCard(Actor);bool Moved=false;FString Command;
            if(Value!=INDEX_NONE){Command=TEXT("play");Moved=D.Play(Actor,Value);}
            else if(D.Phase==EHookDuelPhase::ChooseTarget||D.Phase==EHookDuelPhase::BiteTarget){Command=TEXT("target");Value=D.BotTarget(Actor);Moved=D.ChooseTarget(Actor,Value);}
            else if(D.Phase==EHookDuelPhase::Attack||D.Phase==EHookDuelPhase::ExtraShot){Command=TEXT("fire");Moved=D.BeginShot(Actor);}
            else if(D.Phase==EHookDuelPhase::Revealing)
            {
                Command=TEXT("reveal");if(B.DrawPile.IsEmpty()){B.BeginRestock();B.FinishRestock();}
                if(B.Reveal()){B.Finish();Value=B.Current;Moved=D.BulletReady(FHookBulletDeckState::TypeOf(Value));}
            }
            else if(D.Phase==EHookDuelPhase::Defense){Command=TEXT("resolve");Moved=D.Resolve(Actor);}
            else {Command=D.Phase==EHookDuelPhase::ActionChoice?TEXT("bot_choice"):TEXT("continue");Moved=D.Continue(Actor);}
            ++R.Steps;
            if(Record)R.Trace+=FString::Printf(TEXT("%d,%d,%d,%d,%s,%d\n"),R.Steps,Turn,Phase,Actor,*Command,Value);
            if(D.bRetireBullet){if(!B.RetireCurrent())R.Conserved=false;D.bRetireBullet=false;}
            TSet<int32> Seen;
            for(const auto* Pile:{&B.DrawPile,&B.Discard,&B.Removed})for(int32 Id:*Pile){if(Id<0||Id>=14||Seen.Contains(Id))R.Conserved=false;Seen.Add(Id);}
            if(Seen.Num()!=14||!D.ConservesCards())R.Conserved=false;
            if(!Moved){R.Stalled=true;break;}
            D.RollFaces.Reset();D.PublicDiscards.Reset();
        }
        R.Finished=D.Phase==EHookDuelPhase::Finished;R.Winner=D.Winner;R.Turns=D.Turn;R.Draws=D.DrawnCards;R.Damage=D.DamageReceived;R.Recycles=D.Recycles;R.FirstElimination=D.FirstEliminationTurn;
        for(int32 I=0;I<17;++I){R.Plays[I]=D.PlaysByType[I];R.Resolved[I]=D.ResolvedByType[I];R.Canceled[I]=D.CanceledByType[I];}
        return R;
    }
};
