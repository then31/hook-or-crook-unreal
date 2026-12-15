#pragma once
#include "CoreMinimal.h"
// Spanish card summaries from godot-game/cards.json, rulebook v0.5; Bullseyes, Return to Sender, Sleight of Hand and Switcheroo updated to v0.8.
// Presentation metadata only; this does not resolve card effects.
struct FHookActionCardInfo
{
    const TCHAR* Name;
    const TCHAR* Timing;
    const TCHAR* Effect;
    static const FHookActionCardInfo& ForId(int32 Id)
    {
        static const FHookActionCardInfo Cards[]={
        {TEXT("Bullseyes"), TEXT("Ataque"), TEXT("Añade 1 jugador como objetivo de la bala inicial. Si solo quedan 2 vivos, la bala se resuelve una vez más contra el objetivo.")},
        {TEXT("Doc’s Remedy"), TEXT("Acción rápida"), TEXT("Cura 1 herida y elimina tu estado de congelación o veneno. Debes usarla antes de la cuarta herida.")},
        {TEXT("Guns Down"), TEXT("Acción rápida"), TEXT("En una pausa legal: cada jugador puede descartar hasta 2 cartas y robar la misma cantidad. Tú robas 1 carta adicional.")},
        {TEXT("High Noon"), TEXT("Ataque"), TEXT("Si la bala inicial tiene valor de daño, revela una bala adicional contra el objetivo principal. No hereda otros modificadores.")},
        {TEXT("Outlawed"), TEXT("Acción rápida"), TEXT("Cancela una acción antes de que se resuelva. Puede cancelar otro Outlawed, pero nunca una bala.")},
        {TEXT("Overcharge"), TEXT("Defensa"), TEXT("Evita este daño normal o perforante. Lanza el dado: si aciertas, roba 1 carta.")},
        {TEXT("Peacemaker Peek"), TEXT("Ataque / Defensa"), TEXT("Mira la mano de un jugador elegible. Lanza el dado: si aciertas, toma 1 carta de tu elección.")},
        {TEXT("Purrfect Payback"), TEXT("Defensa"), TEXT("Después de recibir daño de una bala y sobrevivir, todos los demás reciben 1 daño inevitable. Solo una represalia por turno.")},
        {TEXT("Quick Draw"), TEXT("Ataque"), TEXT("Mira las 2 próximas balas y elige cuál queda arriba.")},
        {TEXT("Return to Sender"), TEXT("Ataque / Defensa"), TEXT("Antes de la revelación, conviértete en el objetivo principal; conserva los demás objetivos. En tu defensa, devuelve tu efecto pendiente a quien te lo envió.")},
        {TEXT("Ruthless Negotiation"), TEXT("Ataque / Defensa"), TEXT("Toma 1 carta al azar de la mano de otro jugador elegible.")},
        {TEXT("Second Wind"), TEXT("Ataque / Defensa"), TEXT("Roba 3 cartas de acción y luego descarta 2 de tu elección.")},
        {TEXT("Sleight of Hand"), TEXT("Acción rápida"), TEXT("Antes de resolver una bala distinta de @#$%!, puedes intercambiarla con la del fondo del mazo. Solo en la revelación, antes de que algún objetivo la resuelva.")},
        {TEXT("Snakebite"), TEXT("Ataque"), TEXT("Si la bala inicial no tiene valor de daño, el objetivo principal lanza el dado. Si falla, recibe 1 daño perforante.")},
        {TEXT("Steel Shield Marshal"), TEXT("Defensa"), TEXT("Bloquea el daño normal que ibas a recibir y todo el daño normal durante el resto de este turno.")},
        {TEXT("Switcheroo"), TEXT("Defensa"), TEXT("Redirige tu resolución de la bala a cualquier otro jugador vivo.")},
        {TEXT("Trick Shot"), TEXT("Ataque / Defensa"), TEXT("Cada jugador vivo lanza el dado. Los que aciertan se añaden como objetivos de la bala inicial.")},
        };
        return Cards[FMath::Clamp(Id/4,0,16)];
    }
};
