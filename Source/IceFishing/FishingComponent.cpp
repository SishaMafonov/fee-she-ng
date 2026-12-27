#include "FishingComponent.h"
#include "FishAlmanac.h"
#include "FishSpecies.h"
#include "BackpackComponent.h"
#include "DrillComponent.h"
#include "FireworkComponent.h"
#include "LakeGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Sound/SoundWave.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    // All lengths are in centimetres, matching the pivots in Tools/rod_art.py.
    const FVector TipEye(91,0,-.9f);
    const FVector ReelAxle(10.3f,0,-6.8f);
    constexpr float DropAt = 2.05f;
    constexpr float OnIce = 2.56f;
    constexpr float ReturnAt = 3.72f;
    const TCHAR* const MotionNames[] = {TEXT("Idle"),TEXT("Swim"),TEXT("Bite"),
                                      TEXT("Struggle"),TEXT("Caught"),TEXT("Flop")};

    float Ease(float From, float To, float Value)
    {
        return FMath::SmoothStep(From, To, Value);
    }

    void Thread(UStaticMeshComponent* Segment, FVector Start, FVector End)
    {
        const FVector Span = End - Start;
        Segment->SetWorldTransform(FTransform(Span.Rotation(), Start, FVector(Span.Size()/100.f,1,1)));
    }
}

UFishingComponent::UFishingComponent()
{
    SurgeSound = ConstructorHelpers::FObjectFinder<USoundWave>(TEXT("/Game/Winter/IceCrack")).Object;
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
    for (const TCHAR* Name : {TEXT("AnglerRod"),TEXT("AnglerSpool"),TEXT("RightMitten"),TEXT("LeftMitten"),
                              TEXT("AnglerRod2"),TEXT("AnglerSpool2"),
                              TEXT("FishingLine"),TEXT("FishingFloat")})
    {
        ConstructorHelpers::FObjectFinder<UStaticMesh> Asset(*(FString(TEXT("/Game/Winter/"))+Name));
        Art.Add(FName(Name),Asset.Object);
    }
    for (const auto& Type : LakeBait::Types)
    {
        ConstructorHelpers::FObjectFinder<UStaticMesh> Asset(*(FString(TEXT("/Game/Winter/"))+Type.Hook));
        Art.Add(FName(Type.Hook),Asset.Object);
    }
    static_assert(UE_ARRAY_COUNT(MotionNames)==int32(EMotion::Count),"Missing fish animation");
    for (const auto& Entry : LakeFish::Species)
    {
        const FString Folder = FString(TEXT("/Game/Fish/"))+Entry.Id+TEXT("/");
        FishMeshes.Add(ConstructorHelpers::FObjectFinder<USkeletalMesh>(*(Folder+TEXT("SK_")+Entry.Id)).Object);
        for (const TCHAR* Name : MotionNames)
        {
            const FString Path = Folder+TEXT("A_")+Entry.Id+TEXT("_")+Name;
            Clips.Add(ConstructorHelpers::FObjectFinder<UAnimSequence>(*Path).Object);
        }
    }
}

UStaticMeshComponent* UFishingComponent::AddPart(FName Name)
{
    auto* Part = NewObject<UStaticMeshComponent>(Walker);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);
    Part->SetOnlyOwnerSee(true);
    Part->SetCastShadow(false);
    Part->SetVisibility(false);
    Part->SetStaticMesh(Art.FindChecked(Name));
    Part->RegisterComponent();
    Parts.Add(Part);
    return Part;
}

void UFishingComponent::BeginPlay()
{
    Super::BeginPlay();
    Walker = CastChecked<ALakeWalker>(GetOwner());
    const auto* Lake = GetWorld()->GetAuthGameMode<ALakeGameMode>();
#if !UE_BUILD_SHIPPING
    PikeTrial = FParse::Param(FCommandLine::Get(),TEXT("LakePike"));
#endif
    Journal.Start(Lake ? Lake->Seed : 0,*Walker->Backpack,Lake && Lake->FixedWeather!=INDEX_NONE);
    Sizes.Initialize(Journal.Random.GetInitialSeed() ^ 0x681453);
    const FString Map = UGameplayStatics::GetCurrentLevelName(this,true);
    Almanac = Journal.Controlled ? UFishAlmanac::Load(FString()) :
        UFishAlmanac::Load(TEXT("WinterCareer_")+Map,TEXT("FishAlmanac_")+Map);
    Almanac->RestorePack(*Walker->Backpack);
#if !UE_BUILD_SHIPPING
    if (Journal.Controlled && FParse::Param(FCommandLine::Get(),TEXT("LakeComplete")))
        for (int32 I=0; I<LakeFish::Count; ++I) Almanac->RecordCatch(I);
#endif
    Journal.Event(TEXT("start"),*Walker->Backpack,Walker->GetActorLocation());
    Rod = AddPart(TEXT("AnglerRod"));
    for (const TCHAR* Name : {TEXT("LeftMitten"),TEXT("RightMitten")})
        AddPart(FName(Name))->AttachToComponent(Rod, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    Reel = AddPart(TEXT("AnglerSpool"));
    Reel->AttachToComponent(Rod, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    Reel->SetRelativeLocation(ReelAxle);
    UpperLine = AddPart(TEXT("FishingLine"));
    Float = AddPart(TEXT("FishingFloat"));
    Leader = AddPart(TEXT("FishingLine"));
    Hook = AddPart(LakeBait::Get(Walker->Backpack->Storage.EquippedBait()).Hook);
    Fish = NewObject<USkeletalMeshComponent>(Walker,TEXT("CatchFish"));
    Fish->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Fish->SetGenerateOverlapEvents(false);
    Fish->SetCanEverAffectNavigation(false);
    Fish->SetOnlyOwnerSee(true);
    Fish->SetCastShadow(false);
    Fish->SetVisibility(false);
    Fish->SetSkeletalMesh(FishMeshes[SpeciesIndex]);
    Fish->RegisterComponent();
    Fish->SetComponentTickEnabled(false);
}

void UFishingComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    if (State==ELine::Fishing) FinishAttempt(FFishingFight::EResult::Withdraw);
    if (Almanac) Almanac->SaveIfDirty();
    if (Walker) Journal.Event(TEXT("end"),*Walker->Backpack,Walker->GetActorLocation());
    Super::EndPlay(Reason);
}

void UFishingComponent::SaveCareer()
{
    if (Almanac) Almanac->SavePack(*Walker->Backpack);
}

bool UFishingComponent::IsNextLevelUnlocked() const
{
    return Almanac && Almanac->IsNextLevelUnlocked();
}

void UFishingComponent::Animate(EMotion Next)
{
    if (Motion == Next) return;
    Motion = Next;
    MotionStart = GetWorld()->TimeSeconds;
    const bool Active = Next != EMotion::Count;
    Fish->SetVisibility(Active);
    Fish->SetComponentTickEnabled(Active);
    if (Active) Fish->PlayAnimation(Clips[SpeciesIndex*int32(EMotion::Count)+int32(Next)],true);
}

void UFishingComponent::SelectSpecies(int32 Index)
{
    if (SpeciesIndex == Index) return;
    // Clear the previous animation before switching to a different skeleton.
    const EMotion Previous = Motion;
    Animate(EMotion::Count);
    if (Fish->GetSingleNodeInstance()) Fish->SetAnimation(nullptr);
    SpeciesIndex = Index;
    Fish->SetSkeletalMesh(FishMeshes[Index]);
    if (Preview) Animate(Previous);
}

void UFishingComponent::NextFish()
{
    CyclePreview(1);
}

void UFishingComponent::PreviousFish()
{
    CyclePreview(-1);
}

void UFishingComponent::CyclePreview(int32 Direction)
{
    if (!Preview) return;
    for (int32 Step=1; Step<LakeFish::Count; ++Step)
    {
        const int32 Index = (SpeciesIndex+Step*Direction+LakeFish::Count)%LakeFish::Count;
        if (Almanac->HasCaught(Index))
        {
            SelectSpecies(Index);
            return;
        }
    }
}

void UFishingComponent::ToggleAlmanac()
{
    auto* Pack = Walker->Backpack;
    if (Pack->IsAlmanacOpen()) { Pack->Close(); return; }
    if (HasLineOut() || Pack->IsOpen() || Walker->InShop() || Walker->IsSubmerged() ||
        Walker->Drill->IsDrilling() || Walker->Firework->IsPlaying()) return;
    Stow();
    Journal.Event(TEXT("almanac"),*Pack,Walker->GetActorLocation());
    Pack->Open(::Cast<APlayerController>(Walker->GetController()),UBackpackComponent::EPanel::Almanac);
}

void UFishingComponent::PreviewFish(int32 Index)
{
    if (!Walker->Backpack->IsAlmanacOpen() || !Almanac->HasCaught(Index)) return;
    Journal.Event(TEXT("preview"),*Walker->Backpack,Walker->GetActorLocation(),LakeFish::Species[Index].Id);
    Walker->Backpack->Close();
    SelectSpecies(Index);
    Preview = true;
    Animate(EMotion::Idle);
    SetComponentTickEnabled(true);
}

void UFishingComponent::PosePreview(const FTransform& Eye, float Time)
{
    const float Age = Time-MotionStart;
    const bool Hanging = Motion==EMotion::Caught;
    const float Hop = Motion==EMotion::Flop ? 4*FMath::Square(FMath::Sin(PI*Age)) : 0;
    // Leave room ahead of the hook for the anglerfish's lantern.
    const bool Lantern = Fish->GetBoneIndex(TEXT("Lantern"))!=INDEX_NONE;
    const FVector Nose = Hanging ? FVector(39,-1,Lantern ? 11 : 14) :
        Lantern ? FVector(31,-9,Hop*.55f-1) : FVector(33,-14,Hop-1);
    // Bank into a three-quarter view so the side-to-side stroke is visible.
    const float Bank = Motion==EMotion::Swim || Motion==EMotion::Struggle ? -32.f : 0.f;
    const float Yaw = Lantern && !Hanging ? 68.f : 90.f;
    const FRotator Facing(Hanging ? -80 : 0,Yaw+9*FMath::Sin(Age*1.6f),Bank);
    const float Zoom = 30.f/LakeFish::Species[SpeciesIndex].Length;
    Fish->SetWorldTransform(FTransform(Facing,Nose,FVector(Zoom))*Eye);
}

void UFishingComponent::Toggle()
{
    if (Walker->InShop()) return;
    if (Preview) Stow();
    if (Equipped)
    {
        Stow();
        return;
    }
    if (Walker->IsSubmerged() || Walker->Backpack->IsOpen() || Walker->Drill->IsDrilling()) return;
    const bool Strong = Walker->Backpack->RodLevel>=2;
    Rod->SetStaticMesh(Art.FindChecked(Strong ? TEXT("AnglerRod2") : TEXT("AnglerRod")));
    Reel->SetStaticMesh(Art.FindChecked(Strong ? TEXT("AnglerSpool2") : TEXT("AnglerSpool")));
    Hook->SetStaticMesh(Art.FindChecked(LakeBait::Get(Walker->Backpack->Storage.EquippedBait()).Hook));
    Equipped = true;
    SetComponentTickEnabled(true);
}

void UFishingComponent::ChangeBait()
{
    if (!Equipped || HasLineOut() || Walker->Backpack->IsOpen() || Walker->IsSubmerged()) return;
    auto& Box = Walker->Backpack->Storage;
    if (Box.CycleBait())
    {
        SaveCareer();
        Hook->SetStaticMesh(Art.FindChecked(LakeBait::Get(Box.EquippedBait()).Hook));
        HintUntil = 0.f;
    }
    else if (Box.BaitCount())
    {
        Feedback = TEXT("Buy other bait at Maya's red hut.");
        FeedbackIcon = LakeBait::Get(Box.EquippedBait()).Icon;
        HintUntil = GetWorld()->TimeSeconds+2.f;
    }
}

void UFishingComponent::Stow()
{
    if (State==ELine::Fishing) FinishAttempt(FFishingFight::EResult::Withdraw);
    if (Preview) Fish->SetWorldScale3D(FVector::OneVector);
    Preview = false;
    Animate(EMotion::Count);
    Equipped = false;
    State = ELine::Idle;
    Hole.Reset();
    Cast = Draw = HintUntil = 0.f;
    for (auto* Part : Parts) Part->SetVisibility(false);
    SetComponentTickEnabled(false);
}

void UFishingComponent::Use()
{
    if (Preview)
    {
        Animate(EMotion((int32(Motion)+1)%int32(EMotion::Count)));
        return;
    }
    if (!Equipped || Walker->Backpack->IsOpen() || Walker->IsSubmerged()) return;
    if (IsFishing())
    {
        UpdateFight(GetWorld()->TimeSeconds,FFishingFight::EInput::Press);
        return;
    }
    if (State == ELine::Landed) return;
    if (HasLineOut())
    {
        Retrieve();
        return;
    }
    if (Walker->Backpack->Storage.BaitCount()==0)
    {
        Journal.Event(TEXT("invalid_cast"),*Walker->Backpack,Walker->GetActorLocation(),TEXT("empty_bait"));
        HintUntil = 0.f;
        return;
    }
    auto* Aim = Walker->Drill->AimedHole();
    if (Aim && Aim->IsDepleted())
    {
        Journal.Event(TEXT("invalid_cast"),*Walker->Backpack,Aim->GetActorLocation(),TEXT("depleted"));
        HintUntil = 0.f;
        return;
    }
    if (!Aim || Walker->GetVelocity().SizeSquared2D()>25.f)
    {
        FeedbackIcon = NAME_None;
        Journal.Event(TEXT("invalid_cast"),*Walker->Backpack,Walker->GetActorLocation());
        Feedback = TEXT("Stand still and aim into a drilled hole");
        HintUntil = GetWorld()->TimeSeconds + 1.6f;
        return;
    }
    State = ELine::Lowering;
    Hole = Aim;
    Footing = Walker->GetActorLocation();
    HintUntil = 0.f;
}

void UFishingComponent::Lift()
{
    if (IsFishing() && Fight.Phase==FFishingFight::EPhase::Pulling) Pull(Fight.PullDistance);
}

void UFishingComponent::ToggleHookWidth()
{
    if (!Equipped || HasLineOut() || Walker->Backpack->IsOpen()) return;
    WideHook = !WideHook;
    FeedbackIcon = NAME_None;
    Feedback = WideHook ? TEXT("Wide hook window   /   240 ms") : TEXT("Standard hook window   /   120 ms");
    HintUntil = GetWorld()->TimeSeconds+2.f;
}

void UFishingComponent::Release()
{
    if (IsFishing() && Fight.Phase == FFishingFight::EPhase::Reeling)
        UpdateFight(GetWorld()->TimeSeconds,FFishingFight::EInput::Release);
}

bool UFishingComponent::CapturesMouse() const
{
    // Keep the end of the swipe from swinging the camera past the hole.
    return (IsFishing() && Fight.Phase == FFishingFight::EPhase::Pulling) ||
        (State == ELine::Landed && GetWorld()->TimeSeconds < LandedAt+.4f);
}

void UFishingComponent::Pull(float Forward)
{
    if (!IsFishing() || Forward==0.f) return;
    const auto Outcome = Fight.Pull(GetWorld()->TimeSeconds,Forward);
    if (Outcome != FFishingFight::EResult::Continue) FinishAttempt(Outcome);
}

int32 UFishingComponent::RollPercent()
{
#if WITH_DEV_AUTOMATION_TESTS
    if (TestRolls.Num())
    {
        const int32 Value = TestRolls[0];
        TestRolls.RemoveAt(0);
        return Value;
    }
#endif
    return Journal.Random.RandHelper(100);
}

void UFishingComponent::UpdateFight(float Now, FFishingFight::EInput Input)
{
    const auto* Lake = GetWorld()->GetAuthGameMode<ALakeGameMode>();
    const auto LastPull = Fight.Resistance;
    const bool FirstCheck = Fight.Checks==0;
    const auto Outcome = Fight.Step(Now,Input,[this]() { return RollPercent(); },
        Lake ? Lake->WeatherIntensity() : 0.f);
    if (Fight.UsePressure && FirstCheck && Fight.Checks && Hole.IsValid())
        GetWorld()->GetAuthGameMode<ALakeGameMode>()->Pressure.Add(Hole->GetActorLocation(),Fight.CheckAt(1));
    if (Fight.Resistance==FFishingFight::EPull::Warning && LastPull!=Fight.Resistance)
        UGameplayStatics::PlaySound2D(this,SurgeSound,.65f,1.8f);
    if (Fight.SpeciesIndex != INDEX_NONE && !Fight.LengthMM)
    {
        SelectSpecies(Fight.SpeciesIndex);
        const auto& Range = LakeFish::Sizes[SpeciesIndex];
        Fight.LengthMM = Sizes.RandRange(Range.MinMM,Range.MaxMM);
        // Couple mass loosely to length, with enough variation for separate records.
        const float Fraction = float(Fight.LengthMM-Range.MinMM)/(Range.MaxMM-Range.MinMM);
        Fight.MassG = FMath::RoundToInt(FMath::Lerp(float(Range.MinG),float(Range.MaxG),
            .75f*Fraction*Fraction+.25f*Sizes.FRand()));
    }
    if (Outcome != FFishingFight::EResult::Continue) FinishAttempt(Outcome);
}

// Leaving Fishing is the single point at which a paid cast can exhaust its hole.
void UFishingComponent::FinishAttempt(FFishingFight::EResult Outcome)
{
    using Result = FFishingFight::EResult;
    check(State==ELine::Fishing);
    State = ELine::Retrieving;
    const float Now = GetWorld()->TimeSeconds;
    auto& Box = Walker->Backpack->Storage;
    FeedbackIcon = TEXT("BaitEmpty");
    switch (Outcome)
    {
        case Result::Withdraw:
            Feedback = TEXT("Hook's back! The bait stayed for a swim.");
            break;
        case Result::NoFish:
            Feedback = TEXT("Sneaky fish!\nYour bait vanished without a single wiggle!");
            break;
        case Result::TooHeavy:
        {
            const auto& Entry = LakeFish::Species[SpeciesIndex];
            FeedbackIcon = Entry.Id;
            Feedback = FString::Printf(TEXT("%s got away!\nBring a level %d rod for this big one."),Entry.Label,Entry.MinRodLevel);
            break;
        }
        case Result::Early:
            Feedback = TEXT("Whoops, too soon!\nClick when the marker reaches the green!");
            break;
        case Result::Late:
        case Result::Missed:
            Feedback = TEXT("That fish was quick!\nCatch the marker in the green next time!");
            break;
        case Result::Snapped:
            FeedbackIcon = LakeFish::Species[SpeciesIndex].Id;
            Feedback = TEXT("Line snapped!\nRelease on the surge warning. Reel when the pull eases.");
            break;
        case Result::TooSlow:
            FeedbackIcon = LakeFish::Species[SpeciesIndex].Id;
            Feedback = TEXT("Slack line! It wiggled free.\nHold the left mouse button to reel in.");
            break;
        case Result::MissedPull:
            FeedbackIcon = LakeFish::Species[SpeciesIndex].Id;
            Feedback = TEXT("Too late to lift!\nPush forward or press R within three seconds.");
            break;
        case Result::Caught:
        {
            State = ELine::Landed;
            LandedAt = Now;
            const auto& Entry = LakeFish::Species[SpeciesIndex];
            FeedbackIcon = Entry.Id;
            Kept = Box.StoreFish(Entry.Id);
            const FString Name = FString(Entry.Label).ToLower();
            const TCHAR* Article = FString(TEXT("aeiou")).Contains(Name.Left(1)) ? TEXT("an") : TEXT("a");
            Feedback = FString::Printf(TEXT("Woohoo! You caught %s %s!"),Article,*Name);
            // Landing earns the entry even when a full container forces a release.
            const auto Old = Almanac->Record(SpeciesIndex);
            Feedback += FString::Printf(TEXT("\n%.1f cm   /   %.3f kg"),Fight.LengthMM*.1f,Fight.MassG*.001f);
            if (Fight.LengthMM>Old.LongestMM || Fight.MassG>Old.HeaviestG)
                Feedback += TEXT("   /   Personal best!");
            if (Almanac->RecordCatch(SpeciesIndex,Fight.LengthMM,Fight.MassG,Walker->Backpack))
            {
                Journal.Event(TEXT("discovery"),*Walker->Backpack,Walker->GetActorLocation(),Entry.Id);
                Feedback += IsNextLevelUnlocked() ? TEXT("\nWinter Lake complete! All ten species. See your records [P]")
                    : FString::Printf(TEXT("\nNew in your almanac!   %d / %d species   [P]"),Almanac->Count(),LakeFish::Count);
            }
            if (Almanac->HasUnsavedChanges()) Feedback += TEXT("\nCould not save your almanac.");
            if (!Kept) Feedback += TEXT("\nFull box! Back it goes. Sell some fish to Maya.");
            break;
        }
        default: checkNoEntry(); return;
    }
    const auto* Lake = GetWorld()->GetAuthGameMode<ALakeGameMode>();
    Journal.Finish(Fight,Outcome,Now,*Walker->Backpack,Kept,Lake ? Lake->WeatherIntensity() : 0.f);
    if (Hole.IsValid() && !Fight.UsePressure)
    {
        Hole->FinishAttempt(RollPercent());
        if (Hole->IsDepleted()) Feedback += TEXT("\n")+AFishingHole::MoveHint();
    }
    if (!Box.BaitCount()) Feedback += TEXT("\n")+EmptyBaitHint();
    HintUntil = Now + 4.5f;
}

void UFishingComponent::Retrieve()
{
    if (State == ELine::Fishing) FinishAttempt(FFishingFight::EResult::Withdraw);
    if (State == ELine::Landed) Cast = 0;
    if (HasLineOut()) State = ELine::Retrieving;
}

FVector UFishingComponent::HookPosition() const
{
    return Hook ? Hook->GetComponentLocation() : FVector::ZeroVector;
}

FString UFishingComponent::Prompt() const
{
    if (Preview)
        return FString::Printf(TEXT("%s   /   %s      Arrows   Catches      Click   Motion      P   Almanac"),
            LakeFish::Species[SpeciesIndex].Label,MotionNames[int32(Motion)]);
    if (AttemptInProgress()) return FString();
    if (GetWorld()->TimeSeconds < HintUntil) return Feedback;
    if (HasLineOut()) return FString();
    if (!Walker->Backpack->Storage.BaitCount()) return EmptyBaitHint();
    const auto* Aim = Walker->Drill->AimedHole();
    if (Aim && Aim->IsDepleted()) return AFishingHole::MoveHint();
    return FString();
}

FString UFishingComponent::EmptyBaitHint() const
{
    const auto& Box = Walker->Backpack->Storage;
    if (Box.NeedsWorms()) return TEXT("Out of bait! Ask Maya for free worms at the red hut.");
    if (Box.HasOtherBait()) return TEXT("Jar empty! Press Q to switch bait.");
    for (int32 I=0; I<LakeBait::Count; ++I)
        if (Box.JarStock(EBait(I))) return TEXT("Out of bait! Buy more at Maya's red hut.");
    return TEXT("Out of bait! Sell your catch to Maya at the red hut.");
}

UTexture2D* UFishingComponent::PromptIcon() const
{
    if (GetWorld()->TimeSeconds < HintUntil) return Walker->Backpack->Art(FeedbackIcon);
    return Walker->Backpack->Storage.BaitCount() ? nullptr : Walker->Backpack->Art("BaitEmpty");
}

void UFishingComponent::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta,Type,Tick);
    if (!Walker->IsLocallyControlled() || Walker->IsSubmerged() || Walker->Backpack->IsOpen() ||
        Walker->Drill->IsDrilling() || (HasLineOut() && !Hole.IsValid()))
    {
        Stow();
        return;
    }
    FVector Position;
    FRotator Rotation;
    Walker->GetController()->GetPlayerViewPoint(Position,Rotation);
    const FTransform Eye(Rotation,Position);
    if (Preview)
    {
        PosePreview(Eye,GetWorld()->TimeSeconds);
        return;
    }
    if (HasLineOut())
    {
        const FVector ToHole = (Hole->GetActorLocation()-Position).GetSafeNormal();
        if (!Walker->GetCharacterMovement()->IsMovingOnGround() ||
            FVector::DistSquared2D(Walker->GetActorLocation(),Footing)>FMath::Square(15.f) ||
            FVector::DotProduct(Rotation.Vector(),ToHole)<.92f)
            Retrieve();
    }
    const float Now = GetWorld()->TimeSeconds;
    Draw = FMath::Min(1.f, Draw+Delta/.36f);
    if (State == ELine::Lowering && Draw>=1)
    {
        Cast = FMath::Min(1.f,Cast+Delta/1.85f);
        // Charge once when the hook settles and the encounter begins.
        // Cancelled swings are free. Keep the chosen type even on the last piece.
        if (Cast>=1.f && !Walker->Backpack->Storage.UseBait())
            Retrieve();
        else if (Cast>=1.f)
        {
            State = ELine::Fishing;
            SaveCareer();
            Fight.Begin(Now,Walker->Backpack->RodLevel,Walker->Backpack->Storage.EquippedBait());
            Fight.ForcedSpecies = Journal.ForcedSpecies;
            Fight.PikeTrial = PikeTrial;
            Fight.WideHook = WideHook;
            const auto* Lake = GetWorld()->GetAuthGameMode<ALakeGameMode>();
            const auto Point = Hole->GetActorLocation();
            if (Lake && Lake->HabitatTrial) Fight.Area = LakeFish::AreaAt(Point.X);
            if (Lake && Lake->PressureTrial)
            {
                Fight.UsePressure = true;
                Fight.Penalty = Lake->Pressure.Penalty(Point,Now);
            }
            Journal.BeginCast(Hole->GetActorLocation(),*Walker->Backpack,Lake ? Lake->WeatherIntensity() : 0.f);
        }
    }
    else if (State == ELine::Fishing) UpdateFight(Now,FFishingFight::EInput::Tick);
    else if (State == ELine::Landed)
    {
        Cast = 1.f-Ease(DropAt,ReturnAt,Now-LandedAt);
        if (Cast<=0) Retrieve();
    }
    else if (State == ELine::Retrieving)
    {
        Cast = FMath::Max(0.f,Cast-Delta/1.05f);
        if (Cast<=0)
        {
            State = ELine::Idle;
            Hole.Reset();
        }
    }
    if (!Rod->IsVisible())
        for (auto* Part : Parts) Part->SetVisibility(true);
    Pose(Eye, Now);
}

void UFishingComponent::Pose(const FTransform& Eye, float Time)
{
    const float Raise = 1.f-Ease(0,1,Draw);
    const float Reach = Ease(.06f,.64f,Cast);
    const float Lift = FMath::Sin(PI*Ease(0,.69f,Cast));
    const float Bob = .32f*FMath::Sin(Time*2.35f);
    const bool Biting = IsFishing() && Fight.Phase == FFishingFight::EPhase::Biting;
    const bool Escaping = IsFishing() && Fight.Phase == FFishingFight::EPhase::BreakingFree;
    const bool Pulling = IsFishing() && Fight.Phase == FFishingFight::EPhase::Pulling;
    const bool Reeling = Escaping || Pulling || (IsFishing() && Fight.Phase == FFishingFight::EPhase::Reeling);
    const bool Landed = State == ELine::Landed;
    const float Age = Time-LandedAt;
    const float Display = Landed ? Ease(.4f,1.f,Age) * Cast : 0;
    const float Crank = Reeling && Fight.Held ? (Time-Fight.ReelChangedAt)/Fight.SecondsPerPoint() : 0;
    const float LiftRod = Pulling ? Fight.PullProgress : Landed ? 1.f-Ease(0,.45f,Age) : 0;
    const float Pull = 12.f*LiftRod + (Reeling ? 2.f+1.3f*FMath::Sin(Crank*PI*.5f)+.7f*FMath::Sin(Time*15) : 0);
    const float Bend = Reeling && !Pulling && Fight.ActiveReel ?
        (Fight.Resistance==FFishingFight::EPull::Warning ? .65f+.2f*FMath::Sin(19*Time) :
         Fight.Resistance==FFishingFight::EPull::Surge ? 1.5f+.18f*FMath::Sin(30*Time) : 0) : 0;
    const float Tug = Biting ? Fight.Tug(Time) : Bend;
    const FVector Grip(39+Reach*4,21+Reach*2,-14.5f+Bob+Lift*2-3*Reach-28*Raise+Pull*.37f);
    // Finish just above and to the right of the float, leaving the bore visible.
    const FRotator Aim(17+Lift*11+Bob+4*Reach-26*Raise+Pull-7*Tug+10*Display,
                       -41+29*Reach-24*Display,-3+Lift*5);
    const FTransform Frame = FTransform(Aim,Grip)*Eye;
    Rod->SetWorldTransform(Frame);
    const float Winding = Reeling ? ((Fight.Held && !Fight.ActiveReel ? Fight.ReelStart+Crank : Fight.Progress)-Fight.StartProgress)*90.f : 0;
    Reel->SetRelativeRotation(FRotator(Winding-1080.f*Ease(.24f,1,Cast),0,0));

    const FVector Tip = Frame.TransformPosition(TipEye);
    const FVector Swing = Eye.GetUnitAxis(EAxis::Y) * (1.45f*FMath::Sin(Time*3.4f));
    FVector Bait = Tip + Swing - FVector(0,0,36);
    FVector Bobber = Bait + FVector(0,0,20);
    bool OnHook = false;
    const bool VisibleFish = IsFishing() && Fight.SpeciesIndex != INDEX_NONE;
    if (!VisibleFish && !Landed) Animate(EMotion::Count);
    if (Hole.IsValid())
    {
        // Swing over the centre before letting out the leader. The hook and
        // float pass vertically through the bore even if the player adjusts aim.
        const FVector Water = Hole->WaterPoint();
        const float Align = Landed ? 0 : Ease(.17f,.68f,Cast);
        const float Sink = Ease(.68f,1.f,Cast);
        Bait = FMath::Lerp(Bait, Water+FVector(0,0,24-44*Sink),Align);
        Bait.Z -= 19.f*Tug;
        if (Reeling)
        {
            Bait += FVector(3*FMath::Sin(Time*6),3*FMath::Cos(Time*8),Pull*.68f-3);
        }
        Bobber = Bait + FVector(0,0,20+.55f*Sink*FMath::Sin(Time*4));
        const FRotator Heading(0,Eye.Rotator().Yaw,0);
        const FVector Right = Heading.RotateVector(FVector::RightVector);
        const FVector Forward = Heading.Vector();
        if (VisibleFish)
        {
            const float Until = Fight.BiteAt-Time;
            const float Approach = Ease(0,Fight.ApproachSeconds,Until);
            const float SinkAngle = Reeling ? Ease(0,.55f,Time-Fight.HookedAt) : 0;
            const float Thrash = Reeling ? (1-Ease(88,100,Fight.Progress))*FMath::Sin(10*Time) : 0;
            // A heavy fish tugs, turns nose down, then swims out of sight.
            const float Escape = Escaping ? Ease(.65f,Fight.EscapeSeconds,Time-Fight.HookedAt) : 0;
            const FVector Nose = Bait + Approach*(Forward*(17+2*Bob)-Right*7)
                + Escape*Escape*(Right*45-FVector::UpVector*75);
            const FRotator Facing(-8-82*SinkAngle+13*Thrash+180*Escape,Heading.Yaw+90+16*Thrash,45*(1-SinkAngle));
            Animate(Biting ? EMotion::Bite : Reeling && Escape==0 ? EMotion::Struggle : EMotion::Swim);
            Fish->SetWorldLocationAndRotation(Nose,Facing);
            OnHook = Biting || (Reeling && Escape==0);
        }
        else if (Landed)
        {
            // Pull vertically until the tail clears the rim, then lift toward the camera.
            const auto& Entry = LakeFish::Species[SpeciesIndex];
            const float Extra = FMath::Max(Entry.Length-30.f,0.f);
            const FVector Rise = Water+FVector(0,0,-20+(62+Extra)*Ease(0,.42f,Age));
            const FVector Prize = FMath::Lerp(Rise,Eye.TransformPosition(FVector(69+Extra*.75f,-21-Extra*.48f,14+Extra*.52f)),Ease(.4f,1.f,Age));
            Bait = FMath::Lerp(Bait,Prize,Cast);
            Bobber = FMath::Lerp(Bobber,Bait+(Tip-Bait).GetSafeNormal()*20,Cast);
            const FQuat Hanging = FRotator(-90,Heading.Yaw+90,0).Quaternion();
            const FQuat Presented = Eye.GetRotation()*FRotator(-72,90+9*FMath::Sin(Age*9),0).Quaternion();
            const FQuat FishPose = FQuat::Slerp(Hanging,Presented,Display);
            OnHook = Age<DropAt;
            if (OnHook)
            {
                Animate(EMotion::Caught);
                Fish->SetWorldLocationAndRotation(Bait,FishPose);
            }
            else if (Kept)
            {
                // Release the line and let the fish fall onto its side left of the hole.
                const float Fall = Ease(DropAt,OnIce,Age);
                const float Kick = FMath::Clamp((Age-OnIce)/.86f,0.f,1.f);
                const float Hop = 4*Kick*(1-Kick);
                const FVector Ice = Hole->GetActorLocation()-Right*(29+Entry.Length)+Forward*8+FVector(0,0,Entry.RestHeight+4*Hop);
                const FQuat Side = FRotator(-8*Hop,Heading.Yaw+90,90).Quaternion();
                Animate(Age<OnIce ? EMotion::Caught : EMotion::Flop);
                Fish->SetWorldLocationAndRotation(FMath::Lerp(Prize,Ice,Fall),FQuat::Slerp(FishPose,Side,Fall));
            }
            else
            {
                // Turn head first above the opening, then swim straight down.
                const float TurnOver = Ease(DropAt,OnIce,Age);
                const float Dive = Ease(OnIce,OnIce+.55f,Age);
                Animate(Dive<1 ? EMotion::Swim : EMotion::Count);
                const FVector Nose = FMath::Lerp(Prize,Water+FVector(0,0,25-(84+Extra)*Dive),TurnOver);
                Fish->SetWorldLocationAndRotation(Nose,
                    FQuat::Slerp(FishPose,FRotator(90,Heading.Yaw+90,0).Quaternion(),TurnOver));
            }
        }
    }
    const bool Baited = !Escaping && (IsFishing() ||
        ((State==ELine::Idle || State==ELine::Lowering) && Walker->Backpack->Storage.BaitCount()>0));
    Hook->SetVisibility(!OnHook && Baited);
    Leader->SetVisibility(Baited || OnHook);
    const FRotator Face(0,Eye.Rotator().Yaw+92,0);
    Hook->SetWorldLocationAndRotation(Bait,Face);
    Float->SetWorldLocationAndRotation(Bobber,Face);
    Thread(UpperLine,Tip,Bobber);
    Thread(Leader,Bobber,Bait);
}
