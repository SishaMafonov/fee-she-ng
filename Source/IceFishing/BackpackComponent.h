#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FishingBait.h"
#include "BackpackComponent.generated.h"

enum class EPackItem : uint8 { None, Rod, Container, Drill, Bait, Firework };

struct FPackStorage
{
    static constexpr int32 Side = 10;
    static const EPackItem SingleItems[3];
    static constexpr int32 FishCapacity = 10;
    static constexpr int32 BaitPerJar = 10;
    static constexpr int32 JarsPerCell = 10;
    static constexpr int32 BaitCapacity = BaitPerJar * JarsPerCell;
    static constexpr int32 RodPrice = 50000;

    FPackStorage() { for (int32& Stock : StockJars) Stock = 100; }
    static FString Money(int32 Cents) { return FString::Printf(TEXT("%d.%02d"),Cents/100,Cents%100); }
    int32 Balance() const { return Cash; }
    int32 JarStock(EBait Type = EBait::Worms) const { return StockJars[int32(Type)]; }
    int32 JarsAvailable(EBait Type) const;
    bool BuyJars(int32 Count, EBait Type = EBait::Worms);
    int32 FishCount(FName Species) const;
    int32 CatchValue() const;
    int32 SellOne(FName Species);
    int32 SellAll();
    bool UpgradeRod(int32& Level);
    static constexpr int32 FinderPrice = 15000;
    bool HasFinder() const { return Finder; }
    bool BuyFinder(int32 Level);
    bool NeedsWorms() const;
    bool ClaimWorms();

    FIntRect Bounds(EPackItem Item, int32 Stack = 0) const;
    EPackItem At(FIntPoint Cell) const;
    bool CanMove(EPackItem Item, FIntPoint Cell, int32 Stack = 0) const;
    bool Move(EPackItem Item, FIntPoint Cell, int32 Stack = 0);
    int32 UsedCells() const;
    struct FBaitStack
    {
        FIntPoint Cell;
        int32 Units;
        EBait Type;
        int32 JarCount() const { return FMath::DivideAndRoundUp(Units, BaitPerJar); }
    };
    const TArray<FBaitStack>& BaitStacks() const { return Stacks; }
    int32 BaitIndexAt(FIntPoint Cell) const;
    EBait EquippedBait() const { return ActiveBait; }
    int32 BaitCount(EBait Type) const;
    int32 BaitCount() const { return BaitCount(ActiveBait); }
    int32 JarCount(EBait Type) const;
    int32 JarCount() const { return JarCount(ActiveBait); }
    bool EquipBait(EBait Type);
    bool CycleBait();
    bool HasOtherBait() const;
    bool UseBait();
    bool HasFirework() const { return Rocket.X >= 0; }
    bool UseFirework();
    bool StoreFish(FName Species);
    const TArray<FName>& Catch() const { return Fish; }
#if !UE_BUILD_SHIPPING
    void SetTrialKit(int32 Wallet, EBait Type, int32 Units);
#endif

private:
    friend class UFishAlmanac;
    bool Finder = false;
    int32 Cash = 10000;
    int32 StockJars[LakeBait::Count];
    EBait ActiveBait = EBait::Worms;
    FIntPoint Rod = FIntPoint(0, 0);
    FIntPoint Container = FIntPoint(1, 0);
    FIntPoint Rocket = FIntPoint(5, 0);
    TArray<FBaitStack> Stacks = { { FIntPoint(4, 0), BaitPerJar, EBait::Worms } };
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

    enum class EPanel { Backpack, Catalogue, Almanac };
    void Open(APlayerController* Player, EPanel Panel = EPanel::Backpack);
    void Close();
    bool IsOpen() const { return Window.IsValid(); }
    bool IsAlmanacOpen() const { return IsOpen() && CurrentPanel==EPanel::Almanac; }
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    UTexture2D* Art(FName Key) const { return Textures.FindRef(Key); }
private:
    UPROPERTY()
    TMap<FName, UTexture2D*> Textures;
    EPanel CurrentPanel = EPanel::Backpack;
    TWeakObjectPtr<APlayerController> User;
    TWeakObjectPtr<class UGameViewportClient> Viewport;
    TSharedPtr<class SWidget> Window;
};
