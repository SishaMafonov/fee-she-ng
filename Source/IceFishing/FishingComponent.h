#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FishingFight.h"
#include "LakeJournal.h"
#include "FishingComponent.generated.h"

class AFishingHole;
class ALakeWalker;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class USkeletalMesh;
class UAnimSequence;

UCLASS()
class ICEFISHING_API UFishingComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UFishingComponent();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick) override;

    FLakeJournal Journal;
    void Toggle();
    void ChangeBait();
    UPROPERTY(Transient)
    class UFishAlmanac* Almanac;
    UFUNCTION(BlueprintPure, Category="Fishing")
    bool IsNextLevelUnlocked() const;
    void ToggleAlmanac();
    void PreviewFish(int32 Index);
    int32 SelectedFish() const { return SpeciesIndex; }
    void PreviousFish();
    void NextFish();
    bool IsPreviewing() const { return Preview; }
    void Use();
    void Release();
    void Lift();
    void SaveCareer();
    void ToggleHookWidth();
    bool WideHook = false;
    bool PikeTrial = false;
    bool CapturesMouse() const;
    void Pull(float Forward);
    void Retrieve();
    void Stow();

    bool IsEquipped() const { return Equipped; }
    bool HasLineOut() const { return State != ELine::Idle; }
    bool AttemptInProgress() const { return State==ELine::Lowering || State==ELine::Fishing; }
    UFUNCTION(BlueprintPure, Category="Fishing")
    bool IsFishing() const { return State == ELine::Fishing && Hole.IsValid(); }
    AFishingHole* CurrentHole() const { return Hole.Get(); }
    FVector HookPosition() const;
    FString Prompt() const;
    UTexture2D* PromptIcon() const;
    const FFishingFight* Encounter() const { return IsFishing() ? &Fight : nullptr; }
#if WITH_DEV_AUTOMATION_TESTS
    TArray<int32> TestRolls;
#endif

private:
    enum class ELine { Idle, Lowering, Fishing, Landed, Retrieving };
    ELine State = ELine::Idle;
    bool Equipped = false;
    float Draw = 0.f;
    float Cast = 0.f;
    float HintUntil = 0.f;
    FString Feedback;
    FName FeedbackIcon;
    FFishingFight Fight;
    float LandedAt = 0.f;
    bool Kept = false;
    FRandomStream Sizes;
    void UpdateFight(float Now, FFishingFight::EInput Input);
    int32 RollPercent();
    void FinishAttempt(FFishingFight::EResult Outcome);
    FString EmptyBaitHint() const;
    FVector Footing;
    TWeakObjectPtr<AFishingHole> Hole;
    UPROPERTY()
    ALakeWalker* Walker;
    UPROPERTY()
    TMap<FName,UStaticMesh*> Art;
    UPROPERTY()
    TArray<UStaticMeshComponent*> Parts;

    UStaticMeshComponent* AddPart(FName Name);
    UPROPERTY()
    class USoundWave* SurgeSound;
    UStaticMeshComponent* Rod = nullptr;
    UStaticMeshComponent* Reel = nullptr;
    UStaticMeshComponent* UpperLine = nullptr;
    UStaticMeshComponent* Leader = nullptr;
    UStaticMeshComponent* Float = nullptr;
    UStaticMeshComponent* Hook = nullptr;
    enum class EMotion : uint8 { Idle, Swim, Bite, Struggle, Caught, Flop, Count };
    UPROPERTY()
    TArray<USkeletalMesh*> FishMeshes;
    UPROPERTY()
    TArray<UAnimSequence*> Clips;
    UPROPERTY()
    USkeletalMeshComponent* Fish;
    int32 SpeciesIndex = 0;
    void SelectSpecies(int32 Index);
    void CyclePreview(int32 Direction);
    EMotion Motion = EMotion::Count;
    bool Preview = false;
    float MotionStart = 0;
    void Animate(EMotion Next);
    void PosePreview(const FTransform& Eye, float Time);

    void Pose(const FTransform& Eye, float Time);
};
