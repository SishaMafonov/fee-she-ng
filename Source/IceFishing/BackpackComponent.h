#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BackpackComponent.generated.h"

enum class EPackItem : uint8 { None, Rod, Container, Drill, Bait, Firework };

struct FPackStorage
{
    static constexpr int32 Side = 10;
    static const EPackItem GridItems[4];
    static constexpr int32 FishCapacity = 10;
    static constexpr int32 StartingBait = 10;
    static constexpr int32 JarPrice = 1000;
    static constexpr int32 RodPrice = 50000;

    static FString Money(int32 Cents) { return FString::Printf(TEXT("%d.%02d"),Cents/100,Cents%100); }
    int32 Balance() const { return Cash; }
    int32 BaitStock() const { return Stock; }
    bool BuyJars(int32 Count);
    int32 FishCount(FName Species) const;
    int32 CatchValue() const;
    int32 SellOne(FName Species);
    int32 SellAll();
    bool UpgradeRod(int32& Level);

    FIntRect Bounds(EPackItem Item) const;
    EPackItem At(FIntPoint Cell) const;
    bool CanMove(EPackItem Item, FIntPoint Cell) const;
    bool Move(EPackItem Item, FIntPoint Cell);
    int32 UsedCells() const;
    int32 BaitCount() const { return Jars; }
    bool UseBait();
    bool HasFirework() const { return Rocket.X >= 0; }
    bool UseFirework();
    bool StoreFish(FName Species);
    const TArray<FName>& Catch() const { return Fish; }

private:
    int32 Cash = 10000;
    int32 Stock = 100;
    FIntPoint Rod = FIntPoint(0, 0);
    FIntPoint Container = FIntPoint(1, 0);
    FIntPoint Bait = FIntPoint(4, 0);
    FIntPoint Rocket = FIntPoint(5, 0);
    int32 Jars = StartingBait;
    TArray<FName> Fish;
};

UCLASS()
class ICEFISHING_API UBackpackComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UBackpackComponent();
    FPackStorage Storage;

    // Essential equipment belongs to the player independently of grid contents.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Equipment")
    int32 DrillLevel = 1;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Equipment", meta=(ClampMin="1", ClampMax="5"))
    int32 RodLevel = 1;

    void Open(APlayerController* Player, bool Catalogue = false);
    void Close();
    bool IsOpen() const { return Window.IsValid(); }
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    UTexture2D* Art(FName Key) const { return Textures.FindRef(Key); }
private:
    UPROPERTY()
    TMap<FName, UTexture2D*> Textures;
    TWeakObjectPtr<APlayerController> User;
    TWeakObjectPtr<class UGameViewportClient> Viewport;
    TSharedPtr<class SWidget> Window;
};
