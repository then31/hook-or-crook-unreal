#pragma once
#include "CoreMinimal.h"

// One result per accepted roll. Presentation never samples randomness.
struct FHookDiceState
{
    static constexpr float Duration=1.15f;
    int32 PendingFace=INDEX_NONE, LastFace=INDEX_NONE, CompletedRolls=0;
    float Elapsed=0;
    bool bRolling=false;
    static bool IsMarked(int32 Face) {return Face==0||Face==1;}
    bool Begin(int32 Face)
    {
        if(bRolling||Face<0||Face>=6)return false;
        PendingFace=Face;Elapsed=0;bRolling=true;return true;
    }
    bool Advance(float Delta)
    {
        if(!bRolling||!FMath::IsFinite(Delta)||Delta<=0)return false;
        Elapsed=FMath::Min(Elapsed+Delta,Duration);
        if(Elapsed<Duration)return false;
        LastFace=PendingFace;PendingFace=INDEX_NONE;bRolling=false;++CompletedRolls;
        return true;
    }
    static FVector Normal(int32 Face)
    {
        static const FVector Normals[]={FVector(0,0,1),FVector(0,0,-1),FVector(1,0,0),FVector(-1,0,0),FVector(0,1,0),FVector(0,-1,0)};
        return Normals[FMath::Clamp(Face,0,5)];
    }
    static FQuat Landing(int32 Face)
    {
        // Display tilt exposes three sides. The winning face is always most camera-facing.
        return FRotator(-26,35,-22).Quaternion()*FQuat::FindBetweenNormals(Normal(Face),FVector::UpVector);
    }
};
