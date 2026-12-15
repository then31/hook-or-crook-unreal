#pragma once
#include "RevealMotion.h"
// Compact tabletop-style mixing: short, staggered sideways shakes and a soft settle.
struct FHookShuffleMotion
{
    static constexpr float Duration=.85f;
    static FHookRevealPose Sample(float Time,FVector Origin,int32 Index,int32 Count)
    {
        const float T=FMath::Clamp(Time/Duration,0.f,1.f);
        const float Envelope=FHookRevealMotion::Smooth(T/.12f)*(1.f-FHookRevealMotion::Smooth((T-.68f)/.32f));
        const float Phase=Index*2.399963f;
        const float Wave=FMath::Sin(T*PI*8.f+Phase);
        const float Cross=FMath::Sin(T*PI*6.f+Phase*1.7f);
        const float Rank=Count>1?float(Index)/float(Count-1):0.f;
        FHookRevealPose P;
        P.Position=Origin+FVector(18.f*Cross,38.f*Wave,16.f+Rank*14.f)*Envelope;
        P.Rotation=FRotator(0,90.f+17.f*Wave*Envelope,0).Quaternion()*FQuat(FVector::RightVector,PI+.07f*Cross*Envelope);
        P.Size=FVector2D(240.585f,343.693f)*(1.f+.015f*Envelope);
        return P;
    }
};
