#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "FishAlmanac.generated.h"

class UBackpackComponent;

USTRUCT()
struct FPersonalBest
{
    GENERATED_BODY()
    UPROPERTY(SaveGame)
    int32 Landed = 0;
    UPROPERTY(SaveGame)
    int32 LongestMM = 0;
    UPROPERTY(SaveGame)
    int32 HeaviestG = 0;
};

USTRUCT()
struct FSavedJar
{
    GENERATED_BODY()
    UPROPERTY(SaveGame)
    FIntPoint Cell = FIntPoint::ZeroValue;
    UPROPERTY(SaveGame)
    int32 Units = 0;
    UPROPERTY(SaveGame)
    uint8 Type = 0;
};

// Discovery IDs match the original slot. Career v1 is written separately.
UCLASS()
class ICEFISHING_API UFishAlmanac : public USaveGame
{
    GENERATED_BODY()

public:
    static UFishAlmanac* Load(const FString& SlotName, const FString& LegacySlot = FString());
    bool HasCaught(int32 Index) const;
    int32 Count() const;
    FPersonalBest Record(int32 Index) const;
    bool RecordCatch(int32 Index, int32 LengthMM=0, int32 MassG=0, const UBackpackComponent* Pack=nullptr);
    bool IsNextLevelUnlocked() const { return bNextLevelUnlocked; }
    bool HasUnsavedChanges() const { return bDirty || bReadOnly; }
    void SaveIfDirty();
    void SavePack(const UBackpackComponent& Pack);
    bool RestorePack(UBackpackComponent& Pack);
private:
    UPROPERTY(SaveGame)
    TSet<FName> Caught;
    UPROPERTY(SaveGame)
    bool bNextLevelUnlocked = false;
    UPROPERTY(SaveGame)
    TMap<FName,FPersonalBest> PersonalBests;
    UPROPERTY(SaveGame)
    int32 CareerVersion = 0;
    UPROPERTY(SaveGame)
    int32 Wallet = 0;
    UPROPERTY(SaveGame)
    bool Finder = false;
    UPROPERTY(SaveGame)
    int32 RodLevel = 0;
    UPROPERTY(SaveGame)
    int32 DrillLevel = 0;
    UPROPERTY(SaveGame)
    FIntPoint Rod = FIntPoint::ZeroValue;
    UPROPERTY(SaveGame)
    FIntPoint Container = FIntPoint::ZeroValue;
    UPROPERTY(SaveGame)
    FIntPoint Rocket = FIntPoint::ZeroValue;
    UPROPERTY(SaveGame)
    uint8 EquippedBait = 0;
    UPROPERTY(SaveGame)
    TArray<FSavedJar> Jars;
    UPROPERTY(SaveGame)
    TArray<FName> Fish;
    FString Slot;
    bool bDirty = false;
    bool bReadOnly = false;
};
