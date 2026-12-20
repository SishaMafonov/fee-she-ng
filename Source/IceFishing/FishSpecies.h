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
    };

    constexpr FSpecies Species[] = {
        {TEXT("Perch"),   TEXT("Yellow perch"),    23, 30, 2.9f, 1},
        {TEXT("Crucian"), TEXT("Crucian carp"),    19, 25, 2.6f, 1},
        {TEXT("Bream"),   TEXT("Bream"),           17, 32, 2.5f, 1},
        {TEXT("Carp"),    TEXT("Carp"),            11, 35, 3.7f, 2},
        {TEXT("Pike"),    TEXT("Pike"),            10, 46, 2.9f, 2},
        {TEXT("Zander"),  TEXT("Zander"),          10, 38, 2.7f, 1},
        {TEXT("Eel"),     TEXT("Eel"),              4, 48, 1.8f, 1},
        {TEXT("Catfish"), TEXT("Catfish"),          4, 43, 4.0f, 2},
        {TEXT("Beluga"),  TEXT("Beluga sturgeon"),  1, 50, 3.7f, 2},
        {TEXT("Angler"),  TEXT("Anglerfish"),       1, 34, 5.6f, 1}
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
