#pragma once
#include "CoreMinimal.h"
struct FHookHandFanPose {FVector2D Center,Size;float Angle;};
struct FHookHandFanLayout
{
    // Rediseño v1, etapa 4 (REDISENO_V1.md): cartas de 360 x 509 que asoman desde abajo (borde superior en y 1733-1780)
    // y suben al ser jugables. Se conserva la lógica del abanico (pivote común, paso y rotación); cambia el aspecto.
    // Design viewport 3840 x 2160; the lower card edges extend below the viewport.
    static constexpr float Radius=940.f;
    static constexpr float BaseY=1733.f+509.f*.5f;
    static constexpr float MinTop=1470.f;
    static FHookHandFanPose Get(int32 Index,int32 Count,float Lift)
    {
        const float U=Count>1?2.f*Index/(Count-1)-1.f:0.f;
        const float Spread=Count>1?FMath::Min(1.f,(Count-1)/4.f):0.f;
        const float V=U*Spread;
        // A shared pivot keeps card axes radial and spacing uniform along the arc.
        FHookHandFanPose P;
        P.Size=FVector2D(360.f,509.f);
        P.Angle=FMath::DegreesToRadians(26.f*V);
        P.Center=FVector2D(1920.2015f+Radius*FMath::Sin(P.Angle),
            BaseY+Radius*(1.f-FMath::Cos(P.Angle)));
        const float HalfHeight=(FMath::Abs(FMath::Sin(P.Angle))*P.Size.X+FMath::Abs(FMath::Cos(P.Angle))*P.Size.Y)*.5f;
        P.Center.Y=FMath::Max(MinTop+HalfHeight,P.Center.Y-FMath::Max(0.f,Lift));
        return P;
    }
    // Rediseño v1 (verificación): subida de las jugables. Unas 220 (200 + 40 de foco) hasta 6 cartas;
    // desde 7 baja de forma gradual hasta 90 con 11 o más.
    static constexpr float MinPlayableLift=90.f;
    static float PlayableLift(int32 Count)
    {
        return Count<=6?200.f:FMath::Max(MinPlayableLift,200.f-(Count-6)*22.f);
    }
    // Rótulos que la mano no debe tapar: "MAZO DE BALAS" / "RECARGAR EL TAMBOR" y "Última: <bala>" (y 1574-1626).
    static constexpr float LabelLeft=1460.f,LabelRight=2200.f,LabelBottom=1632.f;
    // Mayor subida con la que el borde superior de la carta no entra en la franja de los rótulos.
    static float SafeLift(int32 Index,int32 Count)
    {
        const FHookHandFanPose P=Get(Index,Count,0.f);
        const FVector2D U(FMath::Cos(P.Angle),FMath::Sin(P.Angle)),N(FMath::Sin(P.Angle),-FMath::Cos(P.Angle));
        const FVector2D A=P.Center-U*P.Size.X*.5f+N*P.Size.Y*.5f,B=P.Center+U*P.Size.X*.5f+N*P.Size.Y*.5f;
        const float X0=FMath::Max(LabelLeft,FMath::Min(A.X,B.X)),X1=FMath::Min(LabelRight,FMath::Max(A.X,B.X));
        if(X0>X1)return 10000.f;
        auto YAt=[&](float X){return FMath::Abs(B.X-A.X)<1.f?FMath::Min(A.Y,B.Y):A.Y+(B.Y-A.Y)*(X-A.X)/(B.X-A.X);};
        return FMath::Max(0.f,FMath::Min(YAt(X0),YAt(X1))-LabelBottom);
    }
};
