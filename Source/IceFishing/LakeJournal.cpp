#include "LakeJournal.h"
#include "BackpackComponent.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

#if !UE_BUILD_SHIPPING
namespace
{
    int32 SpeciesId(const FString& Name)
    {
        for (int32 I=0; I<LakeFish::Count; ++I)
            if (Name.Equals(LakeFish::Species[I].Id,ESearchCase::IgnoreCase)) return I;
        return INDEX_NONE;
    }
}

#endif

void FLakeJournal::Start(int32 Seed, UBackpackComponent& Pack, bool FixedWeather)
{
    StartTime = FPlatformTime::Seconds();
    Session = FGuid::NewGuid().ToString();
    LakeSeed = Seed;
    Random.Initialize(Seed ^ 0x356A11);
#if !UE_BUILD_SHIPPING
    const TCHAR* Args = FCommandLine::Get();
    FString Fish, Bait, Box;
    int32 Wallet=100, Units=10, Level=1;
    Controlled = FixedWeather || FParse::Param(Args,TEXT("LakeComplete")) || FParse::Param(Args,TEXT("unattended")) ||
        FString(Args).Contains(TEXT("Automation RunTests"));
    Controlled |= FParse::Value(Args,TEXT("LakeFish="),Fish);
    Controlled |= FParse::Value(Args,TEXT("LakeBait="),Bait);
    Controlled |= FParse::Value(Args,TEXT("LakeWallet="),Wallet);
    Controlled |= FParse::Value(Args,TEXT("LakeUnits="),Units);
    Controlled |= FParse::Value(Args,TEXT("LakeRod="),Level);
    Controlled |= FParse::Value(Args,TEXT("LakeBox="),Box);
    ForcedSpecies = SpeciesId(Fish);
    if (Controlled)
    {
        EBait Type = EBait::Worms;
        for (int32 I=0; I<LakeBait::Count; ++I)
        {
            if (Bait.Equals(LakeBait::Types[I].Label,ESearchCase::IgnoreCase) ||
                (Bait.IsEmpty() && ForcedSpecies!=INDEX_NONE && LakeFish::Species[ForcedSpecies].Takes(EBait(I))))
            {
                Type = EBait(I);
                break;
            }
        }
        Pack.Storage.SetTrialKit(Wallet,Type,Units);
        Pack.RodLevel = FMath::Clamp(Level,1,2);
        TArray<FString> Names;
        Box.ParseIntoArray(Names,TEXT("+"));
        for (const FString& Name : Names)
            if (SpeciesId(Name)!=INDEX_NONE) Pack.Storage.StoreFish(FName(*Name));
    }
#endif
    const FString Dir = FPaths::ProjectSavedDir()/TEXT("LakeSessions")/
        (Controlled ? TEXT("Controlled") : TEXT("Play"));
    IFileManager::Get().MakeDirectory(*Dir,true);
    File = Dir/(Session+TEXT(".jsonl"));
}

void FLakeJournal::Write(const TCHAR* Kind, const UBackpackComponent& Pack, FVector Point,
    const TSharedRef<FJsonObject>& Row) const
{
    if (File.IsEmpty()) return;
    Row->SetStringField(TEXT("event"),Kind);
    if (ForcedSpecies!=INDEX_NONE) Row->SetStringField(TEXT("forced_species"),LakeFish::Species[ForcedSpecies].Id);
    Row->SetStringField(TEXT("session"),Session);
    Row->SetStringField(TEXT("build"),TEXT("winter-lake-trial-2"));
    Row->SetNumberField(TEXT("seed"),LakeSeed);
    Row->SetBoolField(TEXT("controlled"),Controlled);
    Row->SetNumberField(TEXT("seconds"),FPlatformTime::Seconds()-StartTime);
    Row->SetNumberField(TEXT("x_cm"),Point.X);
    Row->SetNumberField(TEXT("y_cm"),Point.Y);
    Row->SetNumberField(TEXT("rod"),Pack.RodLevel);
    Row->SetNumberField(TEXT("wallet_cents"),Pack.Storage.Balance());
    Row->SetBoolField(TEXT("finder"),Pack.Storage.HasFinder());
    Row->SetNumberField(TEXT("box"),Pack.Storage.Catch().Num());
    int32 BaitLeft=0;
    for (const auto& Stack : Pack.Storage.BaitStacks()) BaitLeft += Stack.Units;
    Row->SetNumberField(TEXT("units_left"),BaitLeft);
    FString Line;
    auto Writer = TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Line);
    FJsonSerializer::Serialize(Row,Writer);
    if (!FFileHelper::SaveStringToFile(Line+LINE_TERMINATOR,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
        &IFileManager::Get(),FILEWRITE_Append))
        UE_LOG(LogTemp,Warning,TEXT("Cannot write lake journal %s"),*File);
}

void FLakeJournal::Event(const TCHAR* Kind, const UBackpackComponent& Pack, FVector Point,
    const TCHAR* Item, int32 Delta, int32 Units) const
{
    auto Row = MakeShared<FJsonObject>();
    if (*Item) Row->SetStringField(TEXT("item"),Item);
    if (FCString::Strcmp(Kind,TEXT("shop"))==0)
    {
        Row->SetNumberField(TEXT("delta_cents"),Delta);
        Row->SetNumberField(TEXT("quantity"),Units);
    }
    if (FCString::Strcmp(Kind,TEXT("discovery"))==0) Row->SetNumberField(TEXT("cast"),CastId);
    Write(Kind,Pack,Point,Row);
}

void FLakeJournal::BeginCast(FVector Point, const UBackpackComponent& Pack, float Weather)
{
    Location = Point;
    InitialWeather = Weather;
    auto Row = MakeShared<FJsonObject>();
    Row->SetNumberField(TEXT("cast"),++CastId);
    Row->SetStringField(TEXT("bait"),LakeBait::Get(Pack.Storage.EquippedBait()).Label);
    Write(TEXT("settled"),Pack,Point,Row);
}

void FLakeJournal::Finish(const FFishingFight& Fight, FFishingFight::EResult Result, float Now,
    const UBackpackComponent& Pack, bool Kept, float Weather) const
{
    using R = FFishingFight::EResult;
    const TCHAR* Outcomes[] = {TEXT("continue"),TEXT("withdraw"),TEXT("empty"),TEXT("early"),TEXT("late"),
        TEXT("missed"),TEXT("slack"),TEXT("weak_rod"),TEXT("late_lift"),TEXT("landed"),TEXT("snapped")};
    const bool Landed = Result==R::Caught;
    const bool Hooked = Fight.HookedAt>0;
    const bool Lift = Fight.Phase==FFishingFight::EPhase::Pulling;
    const bool Reeled = Hooked && Fight.Phase!=FFishingFight::EPhase::BreakingFree;
    const float End = Lift ? Fight.PullUntil-Fight.PullSeconds :
        Fight.ActiveReel && Result!=R::Withdraw ? Fight.HookedAt+Fight.Steps/120.f : Now;
    const auto* Species = Fight.SpeciesIndex==INDEX_NONE ? nullptr : &LakeFish::Species[Fight.SpeciesIndex];
    auto Row = MakeShared<FJsonObject>();
    Row->SetNumberField(TEXT("cast"),CastId);
    Row->SetNumberField(TEXT("weather_start"),InitialWeather);
    Row->SetNumberField(TEXT("weather_end"),Weather);
    Row->SetStringField(TEXT("bait"),LakeBait::Get(Fight.Bait).Label);
    Row->SetNumberField(TEXT("bait_spent"),1);
    Row->SetNumberField(TEXT("bait_cost_cents"),LakeBait::Get(Fight.Bait).JarPrice/FPackStorage::BaitPerJar);
    Row->SetStringField(TEXT("area"),LakeFish::AreaLabel(Fight.Area));
    Row->SetBoolField(TEXT("pressure_trial"),Fight.UsePressure);
    Row->SetNumberField(TEXT("penalty"),Fight.Penalty);
    Row->SetBoolField(TEXT("pike_trial"),Fight.PikeTrial);
    Row->SetBoolField(TEXT("wide_hook"),Fight.WideHook);
    Row->SetNumberField(TEXT("checks"),Fight.Checks);
    Row->SetNumberField(TEXT("bite_s"),Species && Now>=Fight.BiteAt ? Fight.BiteAt-Fight.StartedAt : -1);
    Row->SetStringField(TEXT("species"),Species ? Species->Id : TEXT(""));
    Row->SetNumberField(TEXT("length_mm"),Fight.LengthMM);
    Row->SetNumberField(TEXT("mass_g"),Fight.MassG);
    Row->SetStringField(TEXT("hook"),Hooked ? TEXT("hit") : Fight.Phase==FFishingFight::EPhase::Biting ?
        (Result==R::Withdraw ? TEXT("cancelled") : Outcomes[int32(Result)]) : TEXT("none"));
    Row->SetNumberField(TEXT("reel_s"),Reeled ? End-Fight.HookedAt : 0);
    Row->SetNumberField(TEXT("longest_hold_s"),Fight.LongestHold(End));
    Row->SetStringField(TEXT("lift"),!Lift ? TEXT("none") : Landed ? TEXT("success") :
        Result==R::MissedPull ? TEXT("late") : TEXT("cancelled"));
    Row->SetStringField(TEXT("outcome"),Landed && !Kept ? TEXT("released_full") : Outcomes[int32(Result)]);
    Row->SetNumberField(TEXT("sale_cents"),Landed && Kept && Species ? Species->PriceCents() : 0);
    Write(TEXT("cast"),Pack,Location,Row);
}
