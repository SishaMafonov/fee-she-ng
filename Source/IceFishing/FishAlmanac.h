#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "FishAlmanac.generated.h"

// Each lake has its own save slot. Species IDs survive reordering of the draw table.
UCLASS()
class ICEFISHING_API UFishAlmanac : public USaveGame
{
    GENERATED_BODY()

public:
    static UFishAlmanac* Load(const FString& SlotName);
    bool HasCaught(int32 Index) const;
    int32 Count() const;
    bool RecordCatch(int32 Index);
    bool IsNextLevelUnlocked() const { return bNextLevelUnlocked; }
    bool HasUnsavedChanges() const { return bDirty; }
    void SaveIfDirty();

private:
    UPROPERTY(SaveGame)
    TSet<FName> Caught;
    UPROPERTY(SaveGame)
    bool bNextLevelUnlocked = false;

    FString Slot;
    bool bDirty = false;
};
