#pragma once

#include "CoreMinimal.h"
#include "FishingFight.h"

class UBackpackComponent;
class FJsonObject;

// One journal per local player and outing. Only settled lines have a bait debit.
struct FLakeJournal
{
    void Start(int32 Seed, UBackpackComponent& Pack, bool FixedWeather);
    void Event(const TCHAR* Kind, const UBackpackComponent& Pack, FVector Point,
        const TCHAR* Item = TEXT(""), int32 Delta = 0, int32 Units = 0) const;
    void BeginCast(FVector Point, const UBackpackComponent& Pack, float Weather);
    void Finish(const FFishingFight& Fight, FFishingFight::EResult Result, float Now,
        const UBackpackComponent& Pack, bool Kept, float Weather) const;
    bool Controlled = false;
    int32 ForcedSpecies = INDEX_NONE;
    FString Session;
    FRandomStream Random;
private:
    FString File;
    double StartTime = 0;
    int32 LakeSeed = 0;
    int32 CastId = 0;
    FVector Location = FVector::ZeroVector;
    float InitialWeather = 0;
    void Write(const TCHAR* Kind, const UBackpackComponent& Pack, FVector Point,
        const TSharedRef<FJsonObject>& Row) const;
};
