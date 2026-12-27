#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ThinIce.generated.h"

class UStaticMeshComponent;
class USoundBase;

// Each actor fills an exact opening in the authored sheet. Only the sites
// chosen during map setup tick. No random decisions are made on a footstep.
UCLASS()
class ICEFISHING_API AThinIce : public AActor
{
    GENERATED_BODY()

public:
    AThinIce();
    virtual void Tick(float DeltaSeconds) override;
    static void Generate(UWorld* World, int32 Seed);
    static constexpr int32 WeakCount = 20;
    bool IsWeak() const { return bWeak; }
    bool IsBroken() const { return bBroken; }
    bool IsCracking() const { return Pressure > 0.f; }

    UPROPERTY(VisibleAnywhere, Category="Ice")
    UStaticMeshComponent* Surface;

    UPROPERTY(VisibleAnywhere, Category="Ice")
    UStaticMeshComponent* Hairline;

    UPROPERTY(VisibleAnywhere, Category="Ice")
    UStaticMeshComponent* Fracture;

    UPROPERTY(VisibleAnywhere, Category="Ice")
    UStaticMeshComponent* Water;

    UPROPERTY(EditAnywhere, Category="Ice")
    USoundBase* CrackSound;

    UPROPERTY(EditAnywhere, Category="Ice")
    USoundBase* SplashSound;

private:
    bool bWeak = false;
    bool bBroken = false;
    float Pressure = 0.f;
    float Unloaded = 0.f;
};
