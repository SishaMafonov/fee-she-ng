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
    static constexpr float BiteSeconds = 10.f;
    static constexpr float SweepSeconds = .6f;
    static constexpr float TargetStart = .43f;
    static constexpr float TargetEnd = .57f;
    static constexpr float DrainSeconds = .5f;

    EPhase Phase = EPhase::Waiting;
    float StartedAt = 0;
    int32 Checks = 0;
    int32 SpeciesIndex = INDEX_NONE;
    int32 RodLevel = 1;
    float BiteAt = 0;
    float HookedAt = 0;
    float LastClick = 0;
    int32 Progress = 0;
    int32 Drains = 0;
    int32 Clicks = 0;

    static int32 PullForLevel(int32 Level)
    {
        return FMath::Clamp(Level,1,5);
    }

    static int32 StartForLevel(int32 Level)
    {
        return 5 * FMath::Clamp(Level,1,5);
    }

    void Begin(float Now, int32 Level)
    {
        *this = FFishingFight();
        StartedAt = Now;
        RodLevel = Level;
    }

    float CheckAt(int32 Number) const { return StartedAt + Number * CheckInterval; }

    // Measure from the bite so skipped frames never slow the return trip.
    float Cycle(float Now) const { return FMath::Fmod(Now-BiteAt,2.f*SweepSeconds)/SweepSeconds; }
    float Sweep(float Now) const { return 1.f-FMath::Abs(1.f-Cycle(Now)); }
    static bool InTarget(float Position) { return Position>=TargetStart && Position<=TargetEnd; }

    // Keep the float and rod tip in sync with the green band.
    float Tug(float Now) const
    {
        const float T = Sweep(Now);
        return FMath::SmoothStep(TargetStart-.08f,TargetStart+.02f,T) *
            (1.f-FMath::SmoothStep(TargetEnd,TargetEnd+.1f,T));
    }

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
            if (Now >= BiteAt + BiteSeconds) return EResult::Missed;
            if (!Click) return EResult::Continue;
            const float Position = Sweep(Now);
            if (!InTarget(Position))
            {
                const bool Returning = Cycle(Now)>1.f;
                const bool Early = Returning ? Position>TargetEnd : Position<TargetStart;
                return Early ? EResult::Early : EResult::Late;
            }
            Phase = RodLevel < LakeFish::Species[SpeciesIndex].MinRodLevel ?
                EPhase::BreakingFree : EPhase::Reeling;
            HookedAt = LastClick = Now;
            Progress = StartForLevel(RodLevel);
            return EResult::Continue;
        }
        if (Phase == EPhase::BreakingFree)
            return Now >= HookedAt + EscapeSeconds ? EResult::TooHeavy : EResult::Continue;

        // Account for every half-second even on a slow frame. A click cannot
        // rescue a fish that already reached zero, or reset the drain clock.
        while (Now >= HookedAt+(Drains+1)*DrainSeconds)
        {
            ++Drains;
            if (--Progress==0) return EResult::TooSlow;
        }
        if (Click)
        {
            ++Clicks;
            LastClick = Now;
            Progress = FMath::Min(100,Progress+PullForLevel(RodLevel));
            if (Progress==100) return EResult::Caught;
        }
        return EResult::Continue;
    }
};
