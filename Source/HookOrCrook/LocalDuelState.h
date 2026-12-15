#pragma once
#include "CoreMinimal.h"
#include "BulletCardInfo.h"
#include "ActionCardInfo.h"
#include "BulletDeckState.h"
struct FHookMatchEvent { int32 Turn; FString Kind,Text; };

enum class EHookDuelPhase { AwaitTurn, StartStates, ChooseTarget, Attack, Revealing, AwaitDefense, Defense, BiteTarget, DiscardChoice, Result, Finished, Response, ActionChoice, RevealResponse, Retaliation, GlobalResponse, ExtraShot };
struct FHookDuelPlayerView
{
    TArray<int32> OwnHand;
    int32 OpponentCardCount=0;
    TArray<int32> CardCounts;
};
// Fixed player views; private hands remain in the authoritative local model.
struct FHookLocalDuel
{
    TArray<int32> Hands[6],Draw,Discard,PublicDiscards;
    int32 Wounds[6]={},Frozen[6]={};
    bool Poison[6]={},NoTarget[6]={};
    int32 PlayerCount=2,Difficulty=1;
    int32 Active=0,Target=INDEX_NONE,Primary=INDEX_NONE,Winner=INDEX_NONE,Turn=1,Recycles=0;
    int32 BulletType=0,BiteChooser=INDEX_NONE;
    bool bBlocked=false,bSecondary=false,bRetireBullet=false;
    EHookDuelPhase Phase=EHookDuelPhase::AwaitTurn;
    FRandomStream Random,BotRandom;
    int32 MatchSeed=1,StartingPlayer=0;
    int32 BotProfiles[6]={0,1,2,3,4,0},KnownTopBullet[6]={-1,-1,-1,-1,-1,-1};
    int32 PlaysByType[17]={},ResolvedByType[17]={},CanceledByType[17]={};
    int32 DrawnCards=0,DamageReceived=0,FirstEliminationTurn=0,PoisonDrawsSkipped=0,FrozenSkips=0;
    bool BotQuickDrawUsed[6]={};
    #include "SimulationBotPolicy.inl"
    FString Message;
    TArray<FHookMatchEvent> Events;
    int32 EventSerial=0;
    #include "DuelActions.inl"
    void Log(const FString& Kind,const FString& Text){Events.Add({Turn,Kind,Text});++EventSerial;if(Events.Num()>200)Events.RemoveAt(0);}
    FString Subject(int32 P) const {return P==0?TEXT("Tu personaje"):Name(P);}
    explicit FHookLocalDuel(int32 Seed=1,int32 Players=2,int32 Level=1,int32 FirstPlayer=0):PlayerCount(FMath::Clamp(Players,2,6)),Difficulty(FMath::Clamp(Level,0,2)),Random(Seed),BotRandom(Seed^104729)
    {
        MatchSeed=Seed;StartingPlayer=Active=FMath::Clamp(FirstPlayer,0,PlayerCount-1);
        for(int32 Id=0;Id<68;++Id)if(PlayerCount<=4||Id!=31)Draw.Add(Id);
        Shuffle();
        for(int32 I=0;I<(PlayerCount<=5?5:4);++I)for(int32 P=0;P<PlayerCount;++P)DrawOne(P);
        Events.Reset();EventSerial=0;
        Log(TEXT("PARTIDA"),FString::Printf(TEXT("%d jugadores · %d cartas iniciales por jugador."),PlayerCount,PlayerCount<=5?5:4));
        Log(TEXT("TURNO"),Subject(Active)+TEXT(" tiene el turno."));
        Message=TEXT("Partida preparada.");
    }
    bool Valid(int32 P) const {return P>=0&&P<PlayerCount;}
    bool Alive(int32 P) const {return Valid(P)&&Wounds[P]<4;}
    FString Name(int32 P) const {return P==0?TEXT("Tú"):FString::Printf(TEXT("Bot %d"),P);}
    FString States(int32 P) const
    {return !Alive(P)?TEXT("Eliminado"):Frozen[P]>0?TEXT("Congelado"):Poison[P]?(NoTarget[P]?TEXT("Veneno · No Target"):TEXT("Envenenado")):NoTarget[P]?TEXT("No Target"):TEXT("");}
    void Shuffle(){for(int32 I=Draw.Num()-1;I>0;--I)Draw.Swap(I,Random.RandRange(0,I));}
    bool DrawOne(int32 P)
    {
        if(!Alive(P))return false;
        if(Draw.IsEmpty()&&!Discard.IsEmpty()){Draw=MoveTemp(Discard);Discard.Reset();Shuffle();++Recycles;Log(TEXT("MAZO"),TEXT("El descarte de acciones vuelve al mazo y se baraja."));}
        if(Draw.IsEmpty())return false;
        Hands[P].Add(Draw.Pop());++DrawnCards;Log(TEXT("ROBO"),Subject(P)+TEXT(" roba 1 acción."));return true;
    }
    void DiscardCard(int32 P,int32 Id)
    {Hands[P].RemoveSingle(Id);Discard.Add(Id);PublicDiscards.Add(Id);}
    void Eliminate(int32 P)
    {if(Wounds[P]>=4){if(!FirstEliminationTurn)FirstEliminationTurn=Turn;Log(TEXT("ELIMINACIÓN"),Subject(P)+TEXT(" queda fuera y descarta su mano."));Discard.Append(Hands[P]);PublicDiscards.Append(Hands[P]);Hands[P].Reset();Frozen[P]=0;Poison[P]=NoTarget[P]=false;
     // v0.8: No Target only works with 3+ living players; with 2 left the token returns to the supply.
     if(LivingCount()<3)for(int32 I=0;I<6;++I)NoTarget[I]=false;}}
    bool Wound(int32 P)
    {if(!Alive(P)||Frozen[P]>0)return false;++Wounds[P];++DamageReceived;Log(TEXT("DAÑO"),FString::Printf(TEXT("%s recibe 1 herida · %d/4."),*Subject(P),Wounds[P]));Eliminate(P);return true;}
    bool CheckVictory()
    {
        int32 Living=0,Last=INDEX_NONE;
        for(int32 P=0;P<PlayerCount;++P)if(Alive(P)){++Living;Last=P;}
        if(Living>1)return false;
        Winner=Last;Phase=EHookDuelPhase::Finished;
        Message=Living==0?TEXT("Empate: nadie ha sobrevivido."):Last==0?TEXT("¡Ganaste la partida!"):FString::Printf(TEXT("Bot %d gana la partida."),Last);
        Log(TEXT("FINAL"),Message);return true;
    }
    void Result(const FString& Text){Message=Text;Log(TEXT("EFECTO"),Text);if(!CheckVictory())Phase=EHookDuelPhase::Result;}
    int32 RevealPlayer() const {return ((Valid(Primary)?Primary:Active)+RevealIndex)%PlayerCount;}
    int32 DecisionPlayer() const
    {
        if(Phase==EHookDuelPhase::Finished)return INDEX_NONE;
        if(Phase==EHookDuelPhase::Response)return Priority;
        if(Phase==EHookDuelPhase::ActionChoice)return ChoiceActor;
        if(Phase==EHookDuelPhase::RevealResponse)return RevealPlayer();
        if(Phase==EHookDuelPhase::Retaliation||Phase==EHookDuelPhase::GlobalResponse)return Target;
        if(Phase==EHookDuelPhase::BiteTarget)return BiteChooser;
        return Phase==EHookDuelPhase::AwaitDefense||Phase==EHookDuelPhase::Defense||Phase==EHookDuelPhase::DiscardChoice||Phase==EHookDuelPhase::Result?Target:Active;
    }
    FHookDuelPlayerView ViewFor(int32 P) const
    {
        FHookDuelPlayerView V;if(!Valid(P))return V;
        for(int32 I=0;I<PlayerCount;++I)V.CardCounts.Add(Hands[I].Num());
        V.OwnHand=Hands[P];V.OpponentCardCount=Hands[P==0?1:0].Num();return V;
    }
    void EndTurn()
    {
        // v0.5: the application turn counts; immunity also expires after two other turns.
        for(int32 P=0;P<PlayerCount;++P)if(P!=Active&&Frozen[P]>0)--Frozen[P];
        do{Active=(Active+1)%PlayerCount;}while(!Alive(Active));
        Target=Primary=BiteChooser=INDEX_NONE;bBlocked=bSecondary=false;BulletType=0;++Turn;
        ResetActionsForTurn();
        Phase=EHookDuelPhase::AwaitTurn;Message=TEXT("Turno terminado.");Log(TEXT("TURNO"),Subject(Active)+TEXT(" tiene el turno."));
    }
    bool Continue(int32 P)
    {
        if(P!=DecisionPlayer())return false;
        if(Phase==EHookDuelPhase::Response)return PassResponse(P);
        if(Phase==EHookDuelPhase::ActionChoice)return BotChoice(P);
        if(Phase==EHookDuelPhase::RevealResponse){++RevealIndex;NextRevealWindow();return true;}
        if(Phase==EHookDuelPhase::Retaliation){NextEffect();return true;}
        if(Phase==EHookDuelPhase::GlobalResponse){++GlobalIndex;NextGlobal();return true;}
        if(Phase==EHookDuelPhase::AwaitTurn&&P==Active)
        {
            NoTarget[P]=false;
            if(Frozen[P]>0||Poison[P]){Phase=EHookDuelPhase::StartStates;Message=TEXT("Resuelve tus estados antes del robo. Puedes usar Doc’s Remedy.");}
            else {DrawOne(P);Phase=EHookDuelPhase::ChooseTarget;Message=TEXT("Elige un rival como objetivo.");}
            return true;
        }
        if(Phase==EHookDuelPhase::StartStates&&P==Active)
        {
            Target=P;
            if(Frozen[P]>0){DrawOne(P);Frozen[P]=0;++FrozenSkips;Result(TEXT("Robas 1 carta y pierdes este turno. La congelación termina."));return true;}
            if(Poison[P]){OpenChoice(EChoice::PoisonDraw,P,TEXT("Veneno · decide tu robo de este turno"),{0,1});return true;}
            DrawOne(P);Target=INDEX_NONE;Phase=EHookDuelPhase::ChooseTarget;Message=TEXT("Estados resueltos. Elige un rival.");return true;
        }
        if(Phase==EHookDuelPhase::AwaitDefense&&P==Target)
        {Phase=EHookDuelPhase::Defense;Message=bSecondary?TEXT("Bite the Dust!: 1 daño dirigido. No se puede bloquear."):FString(FHookBulletCardInfo::ForType(BulletType).Effect);return true;}
        if(Phase==EHookDuelPhase::Result&&P==Target){EndTurn();return true;}
        return false;
    }
    bool LegalPrimary(int32 P,int32 Other) const
    {
        if(!Alive(Other)||P==Other)return false;
        // v0.8: No Target only blocks the primary choice, and only with 3+ living players.
        if(!NoTarget[Other]||LivingCount()<3)return true;
        for(int32 I=0;I<PlayerCount;++I)if(I!=P&&Alive(I)&&!NoTarget[I])return false;
        return true;
    }
    int32 LivingCount() const {int32 N=0;for(int32 I=0;I<PlayerCount;++I)if(Alive(I))++N;return N;}
    bool ChooseTarget(int32 P,int32 Other)
    {
        if(Phase==EHookDuelPhase::BiteTarget)
        {
            if(P!=BiteChooser||Other==P||!Alive(Other))return false;
            if(Alive(P)&&!bPaybackUsed)Effects.Insert({P,0,3},0);
            Target=Other;Sender=P;bSecondary=true;bSnakeDamage=false;bBlocked=bPrevented=false;Phase=EHookDuelPhase::AwaitDefense;
            Message=Subject(P)+TEXT(" elige a ")+Name(Other)+TEXT(" para Bite the Dust!: 1 daño dirigido.");Log(TEXT("OBJETIVO"),Message);return true;
        }
        if(Phase!=EHookDuelPhase::ChooseTarget||P!=Active||!LegalPrimary(P,Other))return false;
        for(int32 I=0;I<PlayerCount;++I)if(I!=Other)NoTarget[I]=false;
        Log(TEXT("OBJETIVO"),Subject(P)+TEXT(" apunta a ")+Name(Other)+TEXT("."));Target=Primary=Other;Targets={Other};Phase=EHookDuelPhase::Attack;Message=TEXT("Objetivo elegido. Juega acciones legales o revela la bala.");return true;
    }
    bool BeginShot(int32 P)
    {
        if((Phase!=EHookDuelPhase::Attack&&Phase!=EHookDuelPhase::ExtraShot)||P!=Active||!Alive(Primary))return false;
        for(int32 I=0;I<PlayerCount;++I)KnownTopBullet[I]=INDEX_NONE;
        bBlocked=bSecondary=bRetireBullet=bSnakeDamage=bPrevented=false;Phase=EHookDuelPhase::Revealing;Message=TEXT("Revelando bala...");return true;
    }
    bool BulletReady(int32 Type=0)
    {
        if(Phase!=EHookDuelPhase::Revealing||Type<0||Type>9)return false;
        BulletType=Type;bBulletResolved=false;BulletRecipients.Reset();Log(TEXT("BALA"),Subject(Active)+TEXT(" revela ")+FHookBulletCardInfo::ForType(Type).Name+TEXT("."));
        RevealIndex=0;NextRevealWindow();return true;
    }
    bool NormalDamage() const {return !bSecondary&&!bSnakeDamage&&(BulletType==0||BulletType==3||BulletType==4);}
    bool Resolve(int32 P)
    {
        if(Phase!=EHookDuelPhase::Defense||P!=Target)return false;
        if(!bSecondary&&!bSnakeDamage)bBulletResolved=true;
        BulletRecipients.AddUnique(P);
        if(Frozen[P]>0||!Alive(P)){EffectDone(TEXT("El objetivo no recibe el efecto."));return true;}
        if(bSecondary||bSnakeDamage||BulletType<=4)
        {
            if(bPrevented||(NormalDamage()&&(bBlocked||Shield[P]))){EffectDone(TEXT("Daño prevenido; no se aplica ningún efecto por impacto."));return true;}
            const bool Received=Wound(P);
            // v0.8: one No Target token and one Poisoned token; giving one moves it from its previous holder.
            if(Received&&bPrimaryDirect&&!bSecondary&&!bSnakeDamage&&P==Primary&&Alive(P)&&LivingCount()>=3){for(int32 I=0;I<6;++I)NoTarget[I]=false;NoTarget[P]=true;}
            if(Received&&!bSecondary&&!bSnakeDamage&&BulletType==4&&Alive(P)){for(int32 I=0;I<6;++I)Poison[I]=false;Poison[P]=true;}
            if(Received&&!bSecondary&&!bSnakeDamage&&BulletType==3)
            {
                bool HasRecipient=false;for(int32 I=0;I<PlayerCount;++I)if(I!=P&&Alive(I))HasRecipient=true;
                if(!HasRecipient){EffectDone(TEXT("Bite the Dust!: no quedan objetivos vivos."));return true;}
                BiteChooser=P;Phase=EHookDuelPhase::BiteTarget;
                Message=Name(P)+TEXT(": elige otro jugador para el daño dirigido de Bite the Dust!, incluso si fuiste eliminado.");return true;
            }
            EffectDone(Name(P)+TEXT(" recibe 1 herida."),Received&&!bSnakeDamage);return true;
        }
        switch(BulletType)
        {
        case 5:for(int32 I=0;I<6;++I)Frozen[I]=0;Frozen[P]=2;Poison[P]=NoTarget[P]=false;EffectDone(Name(P)+TEXT(" queda congelado."));break;
        case 6:Wounds[P]=FMath::Max(0,Wounds[P]-1);EffectDone(Name(P)+TEXT(" cura 1 herida."));break;
        case 7:EffectDone(TEXT("Miss!: sin daño ni efectos."));break;
        case 8:DrawOne(P);EffectDone(Name(P)+TEXT(" roba 1 acción."));break;
        case 9:
            if(Hands[P].IsEmpty())EffectDone(TEXT("Shocker!: no hay cartas para descartar."));
            else {Phase=EHookDuelPhase::DiscardChoice;Message=TEXT("Shocker!: selecciona una carta y confirma el descarte.");}break;
        }
        return true;
    }
    bool ConservesCards() const
    {
        TSet<int32> Seen;TArray<const TArray<int32>*> Piles{&Draw,&Discard};for(int32 P=0;P<PlayerCount;++P)Piles.Add(&Hands[P]);
        for(const auto* Pile:Piles)for(int32 Id:*Pile){if(Id<0||Id>=68||Seen.Contains(Id))return false;Seen.Add(Id);}
        for(const auto& Entry:Stack){if(Seen.Contains(Entry.Card))return false;Seen.Add(Entry.Card);}
        if(ResolvingCard!=INDEX_NONE){if(Seen.Contains(ResolvingCard))return false;Seen.Add(ResolvingCard);}
        return Seen.Num()==(PlayerCount<=4?68:67);
    }
};
