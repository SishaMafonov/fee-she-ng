#pragma once

#include "CoreMinimal.h"

namespace LakeFish
{
    // Match the assets in /Game/Fish/<Id>. Measurements are in centimetres.
    struct FSpecies
    {
        const TCHAR* Id;
        const TCHAR* Label;
        int32 Weight;
        float Length;
        float RestHeight;
        int32 MinRodLevel;
        int32 MarketRate;

        // Convert relative market rates to whole game units, then store cents.
        int32 PriceCents() const
        {
            const float Bonus = FMath::Sqrt(23.f / Weight);
            return 500 * FMath::RoundToInt((20 + FMath::Min(80,MarketRate)) * Bonus / 5.f);
        }
    };

    constexpr FSpecies Species[] = {
        {TEXT("Perch"),   TEXT("Yellow perch"),    23, 30, 2.9f, 1, 20},
        {TEXT("Crucian"), TEXT("Crucian carp"),    19, 25, 2.6f, 1, 10},
        {TEXT("Bream"),   TEXT("Bream"),           17, 32, 2.5f, 1, 10},
        {TEXT("Carp"),    TEXT("Carp"),            11, 35, 3.7f, 2, 25},
        {TEXT("Pike"),    TEXT("Pike"),            10, 46, 2.9f, 2, 20},
        {TEXT("Zander"),  TEXT("Zander"),          10, 38, 2.7f, 1, 35},
        {TEXT("Eel"),     TEXT("Eel"),              4, 48, 1.8f, 1, 60},
        {TEXT("Catfish"), TEXT("Catfish"),          4, 43, 4.0f, 2, 20},
        {TEXT("Beluga"),  TEXT("Beluga sturgeon"),  1, 50, 3.7f, 2, 50},
        {TEXT("Angler"),  TEXT("Anglerfish"),       1, 34, 5.6f, 1, 175}
    };
    constexpr int32 Count = UE_ARRAY_COUNT(Species);

    inline int32 Draw(int32 Roll)
    {
        for (int32 I=0; I<Count; ++I)
        {
            Roll -= Species[I].Weight;
            if (Roll<0) return I;
        }
        checkNoEntry();
        return 0;
    }
}
