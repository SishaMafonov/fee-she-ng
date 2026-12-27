#pragma once

#include "CoreMinimal.h"
#include "FishSpecies.h"

// One encounter per cast. Both input and tick check the same deadlines.
struct FFishingFight
{
    enum class EPhase { Waiting, Approaching, Biting, Reeling, Pulling, BreakingFree };
    enum class EInput { Tick, Press, Release };
    enum class EResult { Continue, Withdraw, NoFish, Early, Late, Missed, TooSlow, TooHeavy, MissedPull, Caught };

    static constexpr int32 CheckCount = 4;
    static constexpr float CheckInterval = 5.f;
    // Per-check percentages from clear to blizzard. Steady snow represents
    // wet snow. The bonus tapers as it turns into wind-driven snow.
    static int32 FishChance(float Intensity)
    {
        constexpr int32 Chances[] = {35, 40, 50, 45, 38};
        constexpr int32 Last = UE_ARRAY_COUNT(Chances) - 1;
        const float Level = FMath::Clamp(Intensity, 0.f, 1.f) * Last;
        const int32 Low = FMath::Min(FMath::FloorToInt(Level), Last - 1);
        return FMath::RoundToInt(FMath::Lerp(float(Chances[Low]), float(Chances[Low+1]), Level - Low));
    }

    static constexpr float ApproachSeconds = 1.35f;
    static constexpr float EscapeSeconds = 1.6f;
    static constexpr float BiteSeconds = 10.f;
    static constexpr float SweepSeconds = .6f / .7f; // 70% of the original marker speed
    static constexpr float TargetStart = .43f;
    static constexpr float TargetEnd = .57f;
    static constexpr int32 StartProgress = 5;
    static constexpr float DrainSeconds = 1.f;
    static constexpr float PullSeconds = 3.f;
    static constexpr float PullDistance = 5.f; // About 71 mouse counts at the default sensitivity.

    EPhase Phase = EPhase::Waiting;
    float StartedAt = 0;
    int32 Checks = 0;
    int32 SpeciesIndex = INDEX_NONE;
    int32 RodLevel = 1;
    EBait Bait = EBait::Worms;
    float BiteAt = 0;
    float HookedAt = 0;
    int32 Progress = 0;
    bool Held = false;
    float ReelChangedAt = 0;
    int32 ReelStart = 0;
    float PullUntil = 0;
    float PullProgress = 0;

    float SecondsPerPoint() const
    {
        return LakeFish::Species[SpeciesIndex].MinRodLevel > 1 ? .35f : .1f;
    }

    EResult Pull(float Now, float Forward)
    {
        if (Phase != EPhase::Pulling) return EResult::Continue;
        if (Now >= PullUntil) return EResult::MissedPull;
        PullProgress = FMath::Clamp(PullProgress + Forward/PullDistance,0.f,1.f);
        return PullProgress >= 1.f ? EResult::Caught : EResult::Continue;
    }

    void Begin(float Now, int32 Level, EBait CastBait = EBait::Worms)
    {
        *this = FFishingFight();
        StartedAt = Now;
        RodLevel = Level;
        Bait = CastBait;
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

    EResult Step(float Now, EInput Input, TFunctionRef<int32()> RollPercent, float WeatherIntensity = 0.f)
    {
        const bool Click = Input == EInput::Press;
        if (Phase == EPhase::Waiting)
        {
            // Use cast-relative deadlines even if a slow frame spans several checks.
            while (Checks < CheckCount && Now >= CheckAt(Checks+1))
            {
                ++Checks;
                if (RollPercent() >= FishChance(WeatherIntensity)) continue;
                SpeciesIndex = LakeFish::Draw(RollPercent(),Bait);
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
            HookedAt = ReelChangedAt = Now;
            Progress = ReelStart = StartProgress;
            Held = Phase == EPhase::Reeling;
            return EResult::Continue;
        }
        if (Phase == EPhase::BreakingFree)
            return Now >= HookedAt + EscapeSeconds ? EResult::TooHeavy : EResult::Continue;

        if (Phase == EPhase::Pulling) return Pull(Now,0);

        // Settle the previous button state first, including any skipped frames.
        // Measure from the last transition to avoid accumulating clock drift.
        const float Interval = Held ? SecondsPerPoint() : DrainSeconds;
        while (Now >= ReelChangedAt + (FMath::Abs(Progress-ReelStart)+1)*Interval)
        {
            Progress += Held ? 1 : -1;
            if (Progress==0) return EResult::TooSlow;
            if (Progress==100)
            {
                Phase = EPhase::Pulling;
                Held = false;
                PullUntil = ReelChangedAt + (100-ReelStart)*Interval + PullSeconds;
                return Pull(Now,0);
            }
        }
        if (Input != EInput::Tick && Click != Held)
        {
            Held = Click;
            ReelChangedAt = Now;
            ReelStart = Progress;
        }
        return EResult::Continue;
    }
};
