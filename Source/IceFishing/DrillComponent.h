#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/HUD.h"
#include "Subsystems/WorldSubsystem.h"
#include "DrillComponent.generated.h"

class ALakeWalker;
class UAudioComponent;
class UStaticMeshComponent;
class USoundBase;

// A completed bore is a world-space fishing target, separate from a broken
// thin-ice plate. Its origin is the centre of the cut at lake level.
UCLASS()
class ICEFISHING_API AFishingHole : public AActor
{
    GENERATED_BODY()
public:
    AFishingHole();
    UFUNCTION(BlueprintPure, Category="Fishing")
    FVector WaterPoint() const { return GetActorLocation() - FVector(0,0,7.9f); }
    static constexpr int32 DepletionChance = 12;
    static constexpr int32 RestMetres = 8;
    static FString MoveHint()
    {
        return FString::Printf(TEXT("The fish moved on! Drill a new hole %d metres away."),RestMetres);
    }
    bool IsDepleted() const { return bDepleted; }
    void FinishAttempt(int32 Roll) { bDepleted |= Roll < DepletionChance; }
private:
    bool bDepleted = false;
};

UCLASS()
class ICEFISHING_API UDrillComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UDrillComponent();
    virtual void BeginPlay() override;
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    void Start();
    void Cancel();
    bool IsDrilling() const { return bCutting; }
    float Progress() const { return Elapsed / Duration; }
    FString Prompt() const;
    AFishingHole* AimedHole() const;

private:
    enum class ESpot { NoIce, NoDrill, AimLower, Weak, Hole, Depleted, TooClose, Shallow, Moving, Ready };
    ESpot Inspect(FVector& Point, AFishingHole** OutHole = nullptr) const;
    void Finish();
    void Message(const TCHAR* Text);
    bool IsIce(const UPrimitiveComponent* Floor) const;
    UPROPERTY()
    ALakeWalker* Walker;
    UPROPERTY()
    UStaticMesh* Lake;
    UPROPERTY()
    UStaticMesh* ToolMesh;
    UPROPERTY()
    UStaticMesh* ChipMesh;
    UPROPERTY()
    USoundBase* CuttingSound;
    UPROPERTY()
    UStaticMeshComponent* Auger;
    UPROPERTY()
    UStaticMeshComponent* Shavings;
    UPROPERTY()
    UAudioComponent* Audio;

    bool bCutting = false;
    float Duration = 2.6f;
    float Elapsed = 0.f;
    float MessageUntil = 0.f;
    FString Feedback;
    FVector Target;
    FVector Stance;
    float InitialYaw = 0;
    ESpot Hover = ESpot::NoIce;
};

UCLASS()
class ICEFISHING_API ADrillHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    void DrawFishingResult(const FString& Text, UTexture2D* Icon);
    void DrawFight(const struct FFishingFight& Fight);
    void DrawFirework(const class UFireworkComponent& Show);
};

// A single point-sampled data texture shared by all ice plates in this world.
UCLASS()
class ICEFISHING_API UBoreMap : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    void Cut(UStaticMesh* Lake, FVector Position);
private:
    UPROPERTY()
    UTexture2D* Centers;
};
