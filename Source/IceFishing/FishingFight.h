#pragma once

#include "CoreMinimal.h"
#include "FishSpecies.h"

// One encounter per cast. Both input and tick check the same deadlines.
struct FFishingFight
{
    enum class EPhase { Waiting, Approaching, Biting, Reeling, BreakingFree };
    enum class EResult { Continue, Withdraw, NoFish, Early, Late, Missed, TooSlow, TooHeavy, Caught };

    static constexpr int32 CheckCount = 4;
    static constexpr float CheckInterval = 5.f;
    static constexpr int32 FishChance = 35;
    static constexpr float ApproachSeconds = 1.35f;
    static constexpr float EscapeSeconds = 1.6f;
    static constexpr float SweepSeconds = 2.4f;
    static constexpr float TargetStart = .43f;
    static constexpr float TargetEnd = .57f;
    static constexpr float FightSeconds = 10.f;
    static constexpr float StarterInterval = 1.f;

    EPhase Phase = EPhase::Waiting;
    float StartedAt = 0;
    int32 Checks = 0;
    int32 SpeciesIndex = INDEX_NONE;
    int32 RodLevel = 1;
    float BiteAt = 0;
    float HookedAt = 0;
    float LastClick = 0;
    float MaxGap = 0;
    int32 Clicks = 0;

    static float MaxGapForLevel(int32 Level)
    {
        return StarterInterval + .16f * (FMath::Clamp(Level,1,5) - 1);
    }

    void Begin(float Now, int32 Level)
    {
        *this = FFishingFight();
        StartedAt = Now;
        RodLevel = Level;
        MaxGap = MaxGapForLevel(Level);
    }

    float CheckAt(int32 Number) const { return StartedAt + Number * CheckInterval; }
    float Sweep(float Now) const { return (Now - BiteAt) / SweepSeconds; }

    EResult Step(float Now, bool Click, TFunctionRef<int32()> RollPercent)
    {
        if (Phase == EPhase::Waiting)
        {
            // Use cast-relative deadlines even if a slow frame spans several checks.
            while (Checks < CheckCount && Now >= CheckAt(Checks+1))
            {
                ++Checks;
                if (RollPercent() >= FishChance) continue;
                SpeciesIndex = LakeFish::Draw(RollPercent());
                BiteAt = CheckAt(Checks) + ApproachSeconds;
                Phase = EPhase::Approaching;
                break;
            }
            if (Phase == EPhase::Waiting)
            {
                if (Checks == CheckCount) return EResult::NoFish;
                return Click ? EResult::Withdraw : EResult::Continue;
            }
        }
        if (Phase == EPhase::Approaching)
        {
            if (Now < BiteAt) return Click ? EResult::Withdraw : EResult::Continue;
            Phase = EPhase::Biting;
        }
        if (Phase == EPhase::Biting)
        {
            if (Now >= BiteAt + SweepSeconds) return EResult::Missed;
            if (!Click) return EResult::Continue;
            if (Now < BiteAt + TargetStart * SweepSeconds) return EResult::Early;
            if (Now > BiteAt + TargetEnd * SweepSeconds) return EResult::Late;
            Phase = RodLevel < LakeFish::Species[SpeciesIndex].MinRodLevel ?
                EPhase::BreakingFree : EPhase::Reeling;
            HookedAt = LastClick = Now;
            return EResult::Continue;
        }
        if (Phase == EPhase::BreakingFree)
            return Now >= HookedAt + EscapeSeconds ? EResult::TooHeavy : EResult::Continue;

        // If a frame crosses both deadlines, the first one reached wins.
        const float Finish = HookedAt + FightSeconds;
        if (FMath::Min(Now, Finish) > LastClick + MaxGap) return EResult::TooSlow;
        if (Now >= Finish) return EResult::Caught;
        if (Click)
        {
            ++Clicks;
            LastClick = Now;
        }
        return EResult::Continue;
    }
};
