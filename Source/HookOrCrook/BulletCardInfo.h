#pragma once
#include "CoreMinimal.h"
// Same order as Bullet_00..09, verified against original mini asset hashes.
struct FHookBulletCardInfo
{
    const TCHAR* Name;
    const TCHAR* Type;
    const TCHAR* Effect;
    static const FHookBulletCardInfo& ForType(int32 Type)
    {
        static const FHookBulletCardInfo Cards[]={
        {TEXT("Eat Lead!"), TEXT("Daño normal"), TEXT("El objetivo recibe 1 daño normal.")},
        {TEXT("To the Bone!"), TEXT("Daño perforante"), TEXT("El objetivo recibe 1 daño perforante. No se puede bloquear.")},
        {TEXT("@#$%!"), TEXT("Daño inevitable"), TEXT("Todos reciben 1 daño inevitable, salvo los congelados. Cancela efectos pendientes y termina la cadena. Se retira del juego.")},
        {TEXT("Bite the Dust!"), TEXT("Daño normal"), TEXT("1 daño normal. Si lo recibe, ese jugador elige a otro para recibir 1 daño dirigido.")},
        {TEXT("Rattlesnake!"), TEXT("Daño normal"), TEXT("1 daño normal. El jugador que recibe ese daño queda envenenado.")},
        {TEXT("Freeze!"), TEXT("Estado"), TEXT("El objetivo queda congelado: inmunidad total y pierde los demás estados. Puede perder su siguiente turno.")},
        {TEXT("Lucky Break!"), TEXT("Curación"), TEXT("El objetivo cura 1 herida.")},
        {TEXT("Miss!"), TEXT("Sin efecto"), TEXT("El disparo falla. Sin efecto.")},
        {TEXT("Reload!"), TEXT("Robar carta"), TEXT("El objetivo roba 1 carta de acción.")},
        {TEXT("Shocker!"), TEXT("Descartar carta"), TEXT("El objetivo descarta 1 carta de acción de su elección.")},
        };
        return Cards[FMath::Clamp(Type,0,9)];
    }
};
