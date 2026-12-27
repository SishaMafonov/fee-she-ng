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

    // Trial sizes in millimetres and grams. The art length and sale price
    // are deliberately independent of the two personal records.
    struct FSizeRange { int32 MinMM, MaxMM, MinG, MaxG; };
    constexpr FSizeRange Sizes[] = {
        {180,410,110,1100}, {140,340,90,900}, {220,510,190,1950}, {240,670,300,5100},
        {340,960,400,6700}, {250,700,160,3600}, {300,830,110,1550}, {350,1150,400,12100},
        {420,1400,800,19500}, {210,620,370,3100}
    };
    static_assert(UE_ARRAY_COUNT(Sizes)==Count,"Each fish needs a size range");

    enum class EArea { Original, Shore, Trench };
    inline EArea AreaAt(float X)
    {
        return X<0 ? EArea::Shore : EArea::Trench;
    }
    inline const TCHAR* AreaLabel(EArea Area)
    {
        return Area==EArea::Shore ? TEXT("Western shore") :
            Area==EArea::Trench ? TEXT("Eastern trench") : TEXT("Winter Lake");
    }

    inline FString Targets(EBait Bait)
    {
        TArray<FString> Names;
        for (const auto& Entry : Species)
            if (Entry.Takes(Bait)) Names.Add(Entry.Label);
        return FString::Join(Names,TEXT(", "));
    }

    // Keep the relative rarity of eligible fish. Incompatible species have no
    // interval in this draw, so they cannot take a bite away from the player.
    inline int32 Draw(int32 PercentRoll, EBait Bait, EArea Area=EArea::Original)
    {
        // Only anchovy encounters participate in the first habitat trial.
        constexpr int32 Shore[]  = {0,0,0,0,94,0,0,0,3,3};
        constexpr int32 Trench[] = {0,0,0,0,65,0,0,0,28,7};
        static_assert(UE_ARRAY_COUNT(Shore)==Count && UE_ARRAY_COUNT(Trench)==Count,"Check habitats");
        const int32* Weights = Bait!=EBait::Anchovies || Area==EArea::Original ? nullptr :
            Area==EArea::Shore ? Shore : Trench;
        int32 Total = 0;
        for (int32 I=0; I<Count; ++I)
            if (Species[I].Takes(Bait)) Total += Weights ? Weights[I] : Species[I].Weight;
        if (!Total && Weights) return Draw(PercentRoll,Bait);
        int32 Roll = PercentRoll*Total/100;
        for (int32 I=0; I<Count; ++I)
        {
            if (!Species[I].Takes(Bait)) continue;
            Roll -= Weights ? Weights[I] : Species[I].Weight;
            if (Roll<0) return I;
        }
        checkNoEntry();
        return INDEX_NONE;
    }
}
