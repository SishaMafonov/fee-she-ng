#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LakeWeather.generated.h"

// Each check chooses a neighbouring level. Keep the clock independent of
// rendering, the thin ice layout and fishing rolls.
struct FLakeForecast
{
    static constexpr int32 Blizzard = 4;
    static constexpr double Interval = 300.0;
    static constexpr float Transition = 90.f;

    void Start(int32 Seed, int32 InitialLevel = INDEX_NONE);
    float Advance(float Seconds);

private:
    FRandomStream Random;
    double Elapsed = 0;
    int32 From = 0;
    int32 Target = 0;
};

UCLASS()
class ALakeWeather : public AActor
{
    GENERATED_BODY()
public:
    ALakeWeather();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    float Intensity() const { return LastStorm; }

private:
    friend class FWeatherViews;
    UPROPERTY()
    class UStaticMeshComponent* Snow;
    UPROPERTY()
    class UMaterialInterface* SkyMaterial;
    UPROPERTY()
    class UMaterialInstanceDynamic* Sky;
    UPROPERTY()
    class UMaterialInstanceDynamic* Flakes;
    UPROPERTY()
    class UExponentialHeightFogComponent* Fog;
    UPROPERTY()
    class ULightComponent* Sun;

    FLakeForecast Forecast;
    bool Fixed = false;
    float LastStorm = -1.f;
    FVector2D Drift = FVector2D::ZeroVector;
    void UpdateWeather(float DeltaSeconds);
};
