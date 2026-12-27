#pragma once

#include "CoreMinimal.h"

// Patch coordinates use floor on both sides of the origin. No pressure is
// attached to a hole, and the world owns (and discards) all patch history.
struct FLakePressure
{
    static FIntPoint Patch(FVector Point)
    {
        return FIntPoint(FMath::FloorToInt(Point.X/1600.f),FMath::FloorToInt(Point.Y/1600.f));
    }
    int32 Penalty(FVector Point,float Now) const
    {
        const auto* Found = Patches.Find(Patch(Point));
        if (!Found) return 0;
        const int32 Recovered = FMath::FloorToInt(FMath::Max(0.f,Now-Found->Last-25.f)/5.f);
        return FMath::Max(0,Found->Points-Recovered);
    }
    void Add(FVector Point,float Now)
    {
        const int32 Next = FMath::Min(20,Penalty(Point,Now)+3);
        auto& Value = Patches.FindOrAdd(Patch(Point));
        Value.Last = Now;
        Value.Points = Next;
    }
private:
    struct FActivity { float Last = 0; int32 Points = 0; };
    TMap<FIntPoint,FActivity> Patches;
};
