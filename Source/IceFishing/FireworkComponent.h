#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FireworkComponent.generated.h"

UCLASS()
class ICEFISHING_API UFireworkComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UFireworkComponent();
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick) override;
    void Place();
    bool Light();
    FString Prompt() const;
    bool Occupies(FVector Point) const;
    bool IsPlaying() const { return Phase >= EPhase::Fuse; }

private:
    friend class ADrillHUD;
    friend class FFireworkSequence;
    enum class EPhase { Idle, Placed, Fuse, Flight, Burst };
    EPhase Phase = EPhase::Idle;
    static constexpr float FuseTime = 5.f;
    static constexpr float FlightTime = 1.6f;
    static constexpr float BloomTime = 3.6f;

    UPROPERTY()
    class UStaticMesh* Model;
    UPROPERTY()
    class UStaticMeshComponent* Rocket;
    UPROPERTY()
    class UTexture2D* Spark;
    UPROPERTY()
    class USoundBase* Fizz;
    UPROPERTY()
    USoundBase* Rise;
    UPROPERTY()
    USoundBase* Bloom;

    FVector Base;
    FVector Direction;
    FRotator OriginalView;
    float LitAt = 0;
    float HintUntil = 0;
    bool Ready() const;
    bool FindSpot(FVector& Point) const;
    bool CanLight() const;
    FVector Position(float FlightSeconds) const;
};
