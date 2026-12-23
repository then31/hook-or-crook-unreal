#pragma once
#include "CoreMinimal.h"
// Volumen elegido en Opciones, compartido por la interfaz (AudioUi.inl) y los efectos 3D que traen su propio sonido.
struct FHookAudio
{
    inline static float Effects=.75f;
    inline static float Music=.5f; // la música (MusicUi.inl)
};
