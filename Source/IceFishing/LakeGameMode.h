#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "LakeGameMode.generated.h"

UCLASS()
class ICEFISHING_API ALakeGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ALakeGameMode();
    virtual void StartPlay() override;
    float WeatherIntensity() const;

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
