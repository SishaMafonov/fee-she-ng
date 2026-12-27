#pragma once

#include "CoreMinimal.h"

enum class EBait : uint8 { Worms, Sweetcorn, Minnows, Shrimp, Anchovies, Count };

namespace LakeBait
{
    struct FType
    {
        const TCHAR* Label;
        const TCHAR* Icon;
        const TCHAR* Hook;
        int32 JarPrice; // cents
    };

    constexpr FType Types[] = {
        {TEXT("Worms"),     TEXT("Bait"),         TEXT("BaitedHook"),   1000},
        {TEXT("Sweetcorn"), TEXT("CornBait"),     TEXT("CornHook"),     2500},
        {TEXT("Minnows"),   TEXT("MinnowBait"),   TEXT("MinnowHook"),   5500},
        {TEXT("Shrimp"),    TEXT("ShrimpBait"),   TEXT("ShrimpHook"),  12000},
        {TEXT("Anchovies"), TEXT("AnchovyBait"),  TEXT("AnchovyHook"), 22000}
    };
    constexpr int32 Count = int32(EBait::Count);
    static_assert(Count==UE_ARRAY_COUNT(Types) && Count<=8,"One entry and one mask bit per bait");
    inline const FType& Get(EBait Type) { return Types[int32(Type)]; }
    constexpr uint8 Bit(EBait Type) { return uint8(1u << int32(Type)); }
}
