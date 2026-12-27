#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "LakeAreas.h"
#include "LakeGameMode.generated.h"

UCLASS()
class ICEFISHING_API ALakeGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ALakeGameMode();
    virtual void StartPlay() override;
    float WeatherIntensity() const;
    bool HabitatTrial = false;
    bool PressureTrial = false;
    bool RescueTrial = false;
    bool FinderTrial = false;
    FLakePressure Pressure;
    int32 Seed = 0;
    int32 FixedWeather = INDEX_NONE;

private:
    UPROPERTY()
    class ALakeWeather* Weather;
};

UCLASS()
class ICEFISHING_API ALakeWalker : public ACharacter
{
    GENERATED_BODY()
public:
    ALakeWalker();
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Equipment")
    class UBackpackComponent* Backpack;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Equipment")
    class UDrillComponent* Drill;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Equipment")
    class UFishingComponent* Fishing;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Equipment")
    class UFireworkComponent* Firework;
    UPROPERTY()
    class ATackleShop* Shop;
    bool InShop() const;
    virtual void BeginPlay() override;
    void FallThroughIce();
    bool FindRescue(FVector& Point) const;
    bool IsSubmerged() const { return bSubmerged; }
private:
    FTransform ShoreStart;
    FTimerHandle Recovery;
    bool bSubmerged = false;
    void ReturnToShore();
    void ToggleBackpack();
    void Interact();
    void TryJump();
    void Forward(float Amount);
    void Right(float Amount);
    void Turn(float Amount);
    void LookUp(float Amount);
    void Run();
    void Walk();
};
