#pragma once

#include "CoreMinimal.h"
#include "FishingBait.h"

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
        uint8 Baits;

        bool Takes(EBait Bait) const { return (Baits & LakeBait::Bit(Bait))!=0; }

        FString BaitList() const
        {
            TArray<FString> Names;
            for (int32 I=0; I<LakeBait::Count; ++I)
                if (Takes(EBait(I))) Names.Add(LakeBait::Types[I].Label);
            return FString::Join(Names,TEXT(" / "));
        }

        // Convert relative market rates to whole game units, then store cents.
        int32 PriceCents() const
        {
            const float Bonus = FMath::Sqrt(23.f / Weight);
            return 500 * FMath::RoundToInt((20 + FMath::Min(80,MarketRate)) * Bonus / 5.f);
        }
    };

    constexpr uint8 Worm = LakeBait::Bit(EBait::Worms);
    constexpr uint8 Corn = LakeBait::Bit(EBait::Sweetcorn);
    constexpr uint8 Minnow = LakeBait::Bit(EBait::Minnows);
    constexpr uint8 Shrimp = LakeBait::Bit(EBait::Shrimp);
    constexpr uint8 Anchovy = LakeBait::Bit(EBait::Anchovies);
    constexpr FSpecies Species[] = {
        {TEXT("Perch"),   TEXT("Yellow perch"),    23, 30, 2.9f, 1, 20, Worm | Minnow | Shrimp},
        {TEXT("Crucian"), TEXT("Crucian carp"),    19, 25, 2.6f, 1, 10, Worm},
        {TEXT("Bream"),   TEXT("Bream"),           17, 32, 2.5f, 1, 10, Worm | Corn},
        {TEXT("Carp"),    TEXT("Carp"),            11, 35, 3.7f, 2, 25, Corn},
        {TEXT("Pike"),    TEXT("Pike"),            10, 46, 2.9f, 2, 20, Minnow | Anchovy},
        {TEXT("Zander"),  TEXT("Zander"),          10, 38, 2.7f, 1, 35, Minnow},
        {TEXT("Eel"),     TEXT("Eel"),              4, 48, 1.8f, 1, 60, Shrimp},
        {TEXT("Catfish"), TEXT("Catfish"),          4, 43, 4.0f, 2, 20, Shrimp},
        {TEXT("Beluga"),  TEXT("Beluga sturgeon"),  1, 50, 3.7f, 2, 50, Anchovy},
        {TEXT("Angler"),  TEXT("Anglerfish"),       1, 34, 5.6f, 1, 175, Anchovy}
    };
    constexpr int32 Count = UE_ARRAY_COUNT(Species);

    inline FString Targets(EBait Bait)
    {
        TArray<FString> Names;
        for (const auto& Entry : Species)
            if (Entry.Takes(Bait)) Names.Add(Entry.Label);
        return FString::Join(Names,TEXT(", "));
    }

    // Keep the relative rarity of eligible fish. Incompatible species have no
    // interval in this draw, so they cannot take a bite away from the player.
    inline int32 Draw(int32 PercentRoll, EBait Bait)
    {
        int32 Total = 0;
        for (const auto& Entry : Species)
            if (Entry.Takes(Bait)) Total += Entry.Weight;
        int32 Roll = PercentRoll*Total/100;
        for (int32 I=0; I<Count; ++I)
        {
            if (!Species[I].Takes(Bait)) continue;
            Roll -= Species[I].Weight;
            if (Roll<0) return I;
        }
        checkNoEntry();
        return INDEX_NONE;
    }
}
