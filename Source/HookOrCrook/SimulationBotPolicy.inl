// Adapted from simulation/hook_or_crook/policies.py (default v0.5 rules).
// Decisions read own cards, public counts/states and explicitly revealed choices only.
float BotAggression(int32 P) const {const float V[]={.68f,.94f,.38f,.70f,.72f};return V[FMath::Clamp(BotProfiles[P],0,4)];}
float BotCounter(int32 P) const {const float V[]={.42f,.32f,.72f,.58f,.30f};return V[FMath::Clamp(BotProfiles[P],0,4)];}
float BotChaos(int32 P) const {const float V[]={.35f,.58f,.12f,.30f,.90f};return V[FMath::Clamp(BotProfiles[P],0,4)];}
const TCHAR* BotProfileName(int32 P) const
{const TCHAR* Names[]={TEXT("equilibrado"),TEXT("agresivo"),TEXT("defensivo"),TEXT("oportunista"),TEXT("caótico")};return Names[FMath::Clamp(BotProfiles[P],0,4)];}
float KeepValue(int32 P,int32 Id) const
{
    const float Values[]={1.5f,2.f,.8f,2.f,3.2f,2.6f,1.f,2.9f,1.8f,2.5f,1.1f,1.7f,2.2f,1.6f,2.7f,2.4f,1.3f};
    const int32 Type=FMath::Clamp(Id/4,0,16);float Value=Values[Type];
    if(Type==1&&(Wounds[P]>0||Poison[P]||Frozen[P]))Value+=2.5f;
    if(Type==11&&Hands[P].Num()<=3)Value+=1.4f;
    if(Type==2)Value+=1.f+(Hands[P].Num()>=6?1.f:0.f);
    return Value;
}
int32 LeastValuable(int32 P,const TArray<int32>& Cards) const
{
    int32 Best=INDEX_NONE;float Score=MAX_flt;
    for(int32 Id:Cards){const float V=KeepValue(P,Id);if(V<Score){Score=V;Best=Id;}}return Best;
}
float BulletDanger(int32 Type) const
{const float V[]={2.f,3.8f,5.f,3.4f,3.f,2.3f,-2.f,0.f,-1.5f,1.2f};return V[FMath::Clamp(Type,0,9)];}
int32 PreferredTarget(int32 P,const TArray<int32>& Candidates,bool HandTarget=false)
{
    if(Candidates.IsEmpty())return INDEX_NONE;
    if(Difficulty==0||BotProfiles[P]==4)return Candidates[BotRandom.RandRange(0,Candidates.Num()-1)];
    float Best=-MAX_flt;TArray<int32> Ties;
    for(int32 I:Candidates)
    {
        const float Score=HandTarget?Hands[I].Num()*10.f+Wounds[I]:Wounds[I]*3.f-(Frozen[I]>0?20.f:0.f);
        if(Score>Best){Best=Score;Ties={I};}else if(Score==Best)Ties.Add(I);
    }
    return Ties[BotRandom.RandRange(0,Ties.Num()-1)];
}
int32 BotTarget(int32 P)
{
    TArray<int32> Candidates;for(int32 I=0;I<PlayerCount;++I)if(Phase==EHookDuelPhase::BiteTarget?(I!=P&&Alive(I)):LegalPrimary(P,I))Candidates.Add(I);
    return PreferredTarget(P,Candidates);
}
// Positive means useful to this observer, negative means worth countering.
float PendingBenefit(int32 P,int32 Index,int32 Depth=0) const
{
    if(!Stack.IsValidIndex(Index)||Depth>68)return 0;
    const auto& A=Stack[Index];const int32 Type=A.Card/4;
    if(Type==4&&!A.Targets.IsEmpty())
    {const int32 I=Stack.IndexOfByPredicate([&](const auto& E){return E.Serial==A.Targets[0];});return -PendingBenefit(P,I,Depth+1);}
    if(A.Actor==P)return 2;
    if((Type==0||Type==6||Type==10||Type==15)&&A.Targets.Contains(P))return -2;
    if((Type==3||Type==13)&&Primary==P)return -2;
    if(Type==7)return -2;
    if(Type==9&&(WindowPhase==EHookDuelPhase::Attack?Active:EffectSender())==P)return -2;
    if(Type==1||Type==5||Type==14)return A.Actor==Primary?.7f:-.5f;
    return -.25f;
}
int32 BotCard(int32 P)
{
    if(!Valid(P)||P!=DecisionPlayer())return INDEX_NONE;
    if(Phase==EHookDuelPhase::DiscardChoice)return LeastValuable(P,Hands[P]);
    if(Phase==EHookDuelPhase::ActionChoice)return INDEX_NONE;
    if(Difficulty==0&&BotRandom.FRand()<.45f)return INDEX_NONE;
    if(BotPlays[P]>=8)return INDEX_NONE;
    // Resolve one declared card before declaring another; this also avoids utility recycle loops.
    if(Phase==EHookDuelPhase::Response&&!Stack.IsEmpty()&&Stack.Last().Actor==P)return INDEX_NONE;
    int32 Best=INDEX_NONE;float BestScore=0;
    const auto W=ActionWindow();const bool Attack=W==EHookDuelPhase::Attack;
    int32 Living=0;for(int32 I=0;I<PlayerCount;++I)if(Alive(I))++Living;
    for(int32 Id:Hands[P])
    {
        if(!CardReason(P,Id).IsEmpty())continue;
        const int32 Type=Id/4;float Score=0;
        switch(Type)
        {
        case 1:if(Wounds[P]>=2||Poison[P]||Frozen[P]||(Difficulty<2&&Wounds[P]>0))Score=100;break;
        case 14:Score=90;break;
        case 5:Score=85;break;
        case 15:if(BulletDanger(BulletType)>0||bSecondary)Score=80;break;
        case 9:
            if(!Attack){if(BulletDanger(BulletType)>0||bSecondary)Score=81;}
            else if(KnownTopBullet[P]!=INDEX_NONE&&Snake==0)
            {const int32 T=FHookBulletDeckState::TypeOf(KnownTopBullet[P]);if(T==8||(T==6&&Wounds[P]>0))Score=75;}break;
        case 4:
        {
            float Threat=0;for(int32 I=0;I<Stack.Num();++I)Threat=FMath::Max(Threat,-PendingBenefit(P,I));
            if(Threat>.2f&&BotRandom.FRand()<FMath::Min(.9f,Threat*BotCounter(P)+(Wounds[P]>=3?.25f:0)))Score=95;
            break;
        }
        case 12:if((ActionWindow()==EHookDuelPhase::Defense?Target==P:Targets.Contains(P))&&(BulletType==1||BulletType==3||BulletType==4))Score=70;break;
        case 7:if((BotProfiles[P]!=2&&Living>=3)||Wounds[P]>=2)Score=70;break;
        case 8:if(!BotQuickDrawUsed[P])Score=60;break;
        case 3:case 13:case 0:if(BotRandom.FRand()<BotAggression(P))Score=50-(Type==0?2:0);break;
        case 16:if(Living>=4&&BotRandom.FRand()<BotChaos(P)*(Attack?1.f:.6f))Score=35;break;
        case 11:if(Hands[P].Num()<=(Attack?4:3))Score=55;break;
        case 10:if(BotRandom.FRand()<(Attack?.55f:.22f))Score=40;break;
        case 6:if(BotRandom.FRand()<(Attack?.45f:.18f))Score=38;break;
        case 2:if(Hands[P].Num()>=4)Score=30;break;
        }
        if(Score>BestScore){BestScore=Score;Best=Id;}
    }
    return Best;
}
bool BotChoice(int32 P)
{
    if(Phase!=EHookDuelPhase::ActionChoice||P!=ChoiceActor)return false;
    if(Choice==EChoice::PoisonDraw)return ChooseAction(P,Wounds[P]<3?1:0);
    if(Choice==EChoice::ViewHand)return ChooseAction(P,INDEX_NONE);
    if(ChoiceOptions.IsEmpty())return ChoiceOptional?ChooseAction(P,INDEX_NONE):false;
    int32 Value=ChoiceOptions[0];
    if(Choice==EChoice::GunsDiscard||Choice==EChoice::WindDiscard)
    {
        if(Choice==EChoice::GunsDiscard&&(Hands[P].Num()<=3||GunsDraw>=2))return ChooseAction(P,INDEX_NONE);
        Value=LeastValuable(P,ChoiceOptions);
    }
    else if(Choice==EChoice::PeekHand)
    {for(int32 Id:ChoiceOptions)if(KeepValue(P,Id)>KeepValue(P,Value))Value=Id;}
    else if(Choice==EChoice::PeekBullet)
    {
        // The only bullet identities available here are those exposed by Quick Draw itself.
        for(int32 Id:ChoiceOptions)
        {
            const float Score=BulletDanger(FHookBulletDeckState::TypeOf(Id));
            const float Best=BulletDanger(FHookBulletDeckState::TypeOf(Value));
            if((Primary==P&&Score<Best)||(Primary!=P&&Score>Best))Value=Id;
        }
    }
    else if(Choice==EChoice::Target||Choice==EChoice::SecondTarget)
        Value=PreferredTarget(P,ChoiceOptions,ChoiceCard/4==6||ChoiceCard/4==10);
    else if(Choice==EChoice::CancelAction)
    {
        float Harm=-MAX_flt;for(int32 Id:ChoiceOptions){int32 I=Stack.IndexOfByPredicate([&](const auto& A){return A.Serial==Id;});float Score=-PendingBenefit(P,I);if(Score>Harm){Harm=Score;Value=Id;}}
    }
    return ChooseAction(P,Value);
}
