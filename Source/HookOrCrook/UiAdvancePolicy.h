#pragma once
#include "LocalDuelState.h"
// Presentation policy: never delegates a human decision to the bot policy.
struct FHookUiAdvancePolicy
{
    // 21/12/2026: el usuario pidió acelerar todo paso cuya única salida es la obvia. Si no tienes ninguna carta
    // jugable, defenderte, resolver estados, disparar, empezar el turno o ver el resultado solo admiten un botón.
    // Elegir objetivo entra solo si hay un único objetivo legal.
    static bool CanAdvance(const FHookLocalDuel& D,int32 Player,bool Manual)
    {
        if(Manual||D.DecisionPlayer()!=Player||!D.Alive(Player))return false;
        switch(D.Phase)
        {
        case EHookDuelPhase::Response:case EHookDuelPhase::RevealResponse:
        case EHookDuelPhase::Retaliation:case EHookDuelPhase::GlobalResponse:
        case EHookDuelPhase::AwaitDefense:case EHookDuelPhase::Defense:case EHookDuelPhase::StartStates:
        case EHookDuelPhase::Attack:case EHookDuelPhase::AwaitTurn:case EHookDuelPhase::Result:break;
        case EHookDuelPhase::ChooseTarget:return OnlyTarget(D,Player)!=INDEX_NONE;
        default:return false;
        }
        // Miss! no abre defensa (pedido del usuario, 21/12/2026): solo se espera si tienes Sleight of Hand, la única carta
        // que el reglamento deja usar para cambiar la bala revelada.
        if(PendingMiss(D)){for(int32 Id:D.Hands[Player])if(Id/4==12&&D.CardReason(Player,Id).IsEmpty())return false;return true;}
        for(int32 Id:D.Hands[Player])if(D.CardReason(Player,Id).IsEmpty())return false;
        return true;
    }
    // Una Miss! revelada que aún no se ha resuelto (pausa tras revelarla y su "defensa").
    static bool PendingMiss(const FHookLocalDuel& D)
    {
        if(D.BulletType!=7||D.bSecondary||D.bSnakeDamage)return false;
        return D.Phase==EHookDuelPhase::RevealResponse||D.Phase==EHookDuelPhase::AwaitDefense||D.Phase==EHookDuelPhase::Defense;
    }
    // Tras @#$%! cada superviviente puede responder, uno detrás de otro: la explosión ya dio tiempo a leer el daño.
    static bool BlastAnswer(const FHookLocalDuel& D){return D.Phase==EHookDuelPhase::Retaliation&&D.BulletType==2&&!D.bSecondary&&!D.bSnakeDamage;}
    static int32 OnlyTarget(const FHookLocalDuel& D,int32 Player)
    {
        int32 Only=INDEX_NONE,Count=0;
        for(int32 P=0;P<D.PlayerCount;++P)if(D.LegalPrimary(Player,P)){Only=P;++Count;}
        return Count==1?Only:INDEX_NONE;
    }
    // Ritmo (22/12/2026). Al jugarse una carta o revelarse una bala hay UNA espera para leerla, no una por jugador: el primero
    // que responde la gasta y los demás pasan enseguida. Solo depende de lo que todos ven; no delata qué cartas tiene nadie.
    static constexpr float NextPass=.06f;
    static bool SharedWait(const FHookLocalDuel& D)
    {return (D.Phase==EHookDuelPhase::Response&&D.Passes>0)||(D.Phase==EHookDuelPhase::RevealResponse&&D.RevealIndex>0);}
    // El resultado se deja leer un poco más; el resto es un paso sin contenido nuevo.
    static float Delay(const FHookLocalDuel& D)
    {
        if(SharedWait(D))return NextPass;
        return D.Phase==EHookDuelPhase::Result?1.2f:PendingMiss(D)?.15f:D.Phase==EHookDuelPhase::RevealResponse?.35f:BlastAnswer(D)?.2f:.8f;
    }
    // Lo que espera un bot antes de decidir. Los pasos de trámite de un turno ajeno van más deprisa si no te apunta a ti.
    static float RivalDelay(const FHookLocalDuel& D,int32 Me)
    {
        if(SharedWait(D))return NextPass;
        if(PendingMiss(D))return .15f;
        if(BlastAnswer(D))return .2f;
        const bool OnMe=D.Target==Me&&D.Alive(Me);
        switch(D.Phase)
        {
        case EHookDuelPhase::RevealResponse:return .35f; // la bala ya se leyó en su escena
        case EHookDuelPhase::AwaitDefense:return .3f;
        case EHookDuelPhase::AwaitTurn:return .4f;
        case EHookDuelPhase::StartStates:case EHookDuelPhase::Result:case EHookDuelPhase::Retaliation:return .5f;
        case EHookDuelPhase::ChooseTarget:return .9f;
        case EHookDuelPhase::Attack:return OnMe?1.25f:.7f;
        case EHookDuelPhase::ActionChoice:case EHookDuelPhase::DiscardChoice:return .8f;
        default:return 1.25f;
        }
    }
};
