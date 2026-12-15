#pragma once
#include "CoreMinimal.h"
struct FHookRevealPose {FVector Position;FQuat Rotation;FVector2D Size;};
struct FHookRevealMotion
{
    static constexpr float Duration=1.05f;
    static constexpr float RewindDuration=.30f,RewindStagger=.05f;
    static float Smooth(float T){T=FMath::Clamp(T,0.f,1.f);return T*T*T*(T*(T*6.f-15.f)+10.f);}
    static FHookRevealPose Sample(float Time,FVector From,FVector To,FVector2D FromSize,FVector2D ToSize)
    {
        const float T=FMath::Clamp(Time/Duration,0.f,1.f);
        const float Move=Smooth((T-.06f)/.88f),Flip=Smooth((T-.16f)/.66f);
        const float Arc=FMath::Square(FMath::Sin(PI*T));
        FHookRevealPose P;
        P.Position=FMath::Lerp(From,To,Move)+FVector(65.f*Arc,0,290.f*Arc);
        P.Size=FMath::Lerp(FromSize,ToSize,Move)*(1.f+.025f*Arc);
        P.Rotation=FRotator(0,90.f-7.f*Arc,0).Quaternion()*FQuat(FVector::RightVector,PI*(1.f-Flip));
        return P;
    }
};
