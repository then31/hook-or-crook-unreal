#pragma once
#include "CoreMinimal.h"
// Rediseño v1, etapa 3: centro de la mesa. Posiciones en unidades de diseño (3840 x 2160),
// compartidas por el controlador (objetos 3D) y la interfaz Slate (clics y etiquetas).
// La cámara es ortográfica cenital: diseño (x, y) = mundo (1080 - y, x - 1920).
struct FHookTableLayout
{
    // Tambor de revólver (mazo de balas): disco de 360 con esquina en (1440, 1200).
    static FVector2D DrumCenter(){return FVector2D(1620,1380);}
    static constexpr float DrumRadius=180.f;
    // Última bala revelada: 250 x 350 con esquina en (1896, 1210), girada -4°.
    static FVector2D BulletDiscardCenter(){return FVector2D(2021,1385);}
    static FVector2D BulletDiscardSize(){return FVector2D(250,350);}
    static constexpr float BulletDiscardYaw=86.f; // 90° mira a la cámara; -4° en pantalla
    // Dado: ancho 187 con esquina en (2232, 1296).
    static FVector2D DieCenter(){return FVector2D(2325.5f,1389.5f);}
    static constexpr float DieWidth=187.f;
    // Descarte de acciones: pila pequeña a la derecha del dado.
    static FVector2D ActionDiscardCenter(){return FVector2D(2580,1390);}
    static FVector2D ActionDiscardSize(){return FVector2D(200,283);}
    // Mazo de acciones (no aparece en el concepto): a la derecha del descarte, mismo tamaño que antes.
    static FVector2D ActionDeckCenter(){return FVector2D(2850,1390);}
    static FVector2D ActionDeckSize(){return FVector2D(256,361);}

    static FVector World(FVector2D Design,float Z){return FVector(1080.f-Design.Y,Design.X-1920.f,Z);}
    static FBox2D Rect(FVector2D Center,FVector2D Size){return FBox2D(Center-Size*.5f,Center+Size*.5f);}
    static bool Inside(FVector2D Center,FVector2D Size,FVector2D P){return Rect(Center,Size).IsInside(P);}
};
