#pragma once

#include "CoreMinimal.h"
#include "FishSpecies.h"

// One encounter per cast. Both input and tick check the same deadlines.
struct FFishingFight
{
    enum class EPhase { Waiting, Approaching, Biting, Reeling, Pulling, BreakingFree };
    enum class EInput { Tick, Press, Release };
    enum class EResult { Continue, Withdraw, NoFish, Early, Late, Missed, TooSlow, TooHeavy, MissedPull, Caught, Snapped };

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
    LakeFish::EArea Area = LakeFish::EArea::Original;
    int32 Penalty = 0;
    bool UsePressure = false;
    int32 SpeciesIndex = INDEX_NONE;
    int32 LengthMM = 0;
    int32 MassG = 0;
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
    // The trial changes only the pike reel. Timing and strength are independent
    // of rod compatibility and of the random streams used by the bite checks.
    bool PikeTrial = false;
    bool WideHook = false;
    bool ActiveReel = false;
    float Tension = 0;
    float Stamina = 100;
    float Line = StartProgress;
    int32 Steps = 0;
    enum class EPull { Calm, Warning, Surge, Tired };
    EPull Resistance = EPull::Calm;
    struct FPattern
    {
        float Calm = 2.5f;
        float Warning = 1.f;
        float Surge = 1.5f;
        float Strength = 91.f;
        float Exhaustion = 11.f;
        float Recovery = 52.f;
    } Pattern;
    float BestHold = 0;
    int32 ForcedSpecies = INDEX_NONE;

    float LongestHold(float Now) const
    {
        return Held ? FMath::Max(BestHold,Now-ReelChangedAt) : BestHold;
    }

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
    float BandStart() const { return WideHook ? .36f : TargetStart; }
    float BandEnd() const { return WideHook ? .64f : TargetEnd; }
    bool InTarget(float Position) const { return Position>=BandStart() && Position<=BandEnd(); }

    // Keep the float and rod tip in sync with the green band.
    float Tug(float Now) const
    {
        const float T = Sweep(Now);
        return FMath::SmoothStep(BandStart()-.08f,BandStart()+.02f,T) *
            (1.f-FMath::SmoothStep(BandEnd(),BandEnd()+.1f,T));
    }

    EResult ActiveStep(float Now)
    {
        // Sample at absolute 1/120 s boundaries. An input settles the old state
        // through its timestamp. A skipped frame cannot extend the lift window.
        constexpr float Hz = 120.f;
        const float Period = Pattern.Calm+Pattern.Warning+Pattern.Surge;
        while (Now >= HookedAt+(Steps+1)/Hz)
        {
            const float Beat = FMath::Fmod(Steps++/Hz,Period);
            const float Effort = .35f+.65f*Stamina/100.f;
            const bool Warning = Beat>=Pattern.Calm && Beat<Pattern.Calm+Pattern.Warning;
            const bool Surge = Beat>=Pattern.Calm+Pattern.Warning &&
                Beat<Pattern.Calm+Pattern.Warning+Pattern.Surge*(Stamina<35 ? .55f : 1.f);
            Resistance = Warning ? EPull::Warning : Surge ? EPull::Surge :
                Stamina<35 ? EPull::Tired : EPull::Calm;
            const float Gain = Surge ? 1.f : Warning ? 8.f : 13.f+4.f*(1.f-Effort);
            const float Load = Surge ? Pattern.Strength : Warning ? 16.f : 6.f;
            Line = FMath::Clamp(Line+(Held ? Gain : Surge ? -6.f : -3.f)/Hz,0.f,100.f);
            Tension = FMath::Clamp(Tension+(Held ? Load*Effort : -Pattern.Recovery)/Hz,0.f,100.f);
            if (Held) Stamina = FMath::Max(0.f,Stamina-Pattern.Exhaustion/Hz);
            Progress = Line>0 ? FMath::Max(1,FMath::FloorToInt(Line)) : 0;
            const float At = HookedAt+Steps/Hz;
            if (Tension>=100 || Line<=0 || Line>=100)
            {
                BestHold = LongestHold(At);
                Held = false;
                if (Tension>=100) return EResult::Snapped;
                if (Line<=0) return EResult::TooSlow;
                Phase = EPhase::Pulling;
                PullUntil = At+PullSeconds;
                return Pull(Now,0);
            }
        }
        return EResult::Continue;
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
                if (ForcedSpecies==INDEX_NONE && RollPercent() >= FishChance(WeatherIntensity)-Penalty) continue;
                SpeciesIndex = ForcedSpecies!=INDEX_NONE ? ForcedSpecies : LakeFish::Draw(RollPercent(),Bait,Area);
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
                const bool Early = Returning ? Position>BandEnd() : Position<BandStart();
                return Early ? EResult::Early : EResult::Late;
            }
            Phase = RodLevel < LakeFish::Species[SpeciesIndex].MinRodLevel ?
                EPhase::BreakingFree : EPhase::Reeling;
            HookedAt = ReelChangedAt = Now;
            Progress = ReelStart = StartProgress;
            Held = Phase == EPhase::Reeling;
            ActiveReel = Held && PikeTrial && FCString::Strcmp(LakeFish::Species[SpeciesIndex].Id,TEXT("Pike"))==0;
            return EResult::Continue;
        }
        if (Phase == EPhase::BreakingFree)
            return Now >= HookedAt + EscapeSeconds ? EResult::TooHeavy : EResult::Continue;

        if (Phase == EPhase::Pulling) return Pull(Now,0);

        // Settle the previous button state first, including any skipped frames.
        // Measure from the last transition to avoid accumulating clock drift.
        if (ActiveReel)
        {
            const auto Result = ActiveStep(Now);
            if (Result!=EResult::Continue || Phase==EPhase::Pulling) return Result;
        }
        const float Interval = Held ? SecondsPerPoint() : DrainSeconds;
        while (!ActiveReel && Now >= ReelChangedAt + (FMath::Abs(Progress-ReelStart)+1)*Interval)
        {
            Progress += Held ? 1 : -1;
            if (Progress==0) return EResult::TooSlow;
            if (Progress==100)
            {
                Phase = EPhase::Pulling;
                PullUntil = ReelChangedAt + (100-ReelStart)*Interval + PullSeconds;
                BestHold = LongestHold(PullUntil-PullSeconds);
                Held = false;
                return Pull(Now,0);
            }
        }
        if (Input != EInput::Tick && Click != Held)
        {
            BestHold = LongestHold(Now);
            Held = Click;
            ReelChangedAt = Now;
            ReelStart = Progress;
        }
        return EResult::Continue;
    }
};
