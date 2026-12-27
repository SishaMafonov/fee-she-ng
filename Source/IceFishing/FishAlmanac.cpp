#include "FishAlmanac.h"
#include "FishSpecies.h"
#include "Kismet/GameplayStatics.h"

UFishAlmanac* UFishAlmanac::Load(const FString& SlotName)
{
    UFishAlmanac* Book = nullptr;
    if (UGameplayStatics::DoesSaveGameExist(SlotName,0))
        Book = Cast<UFishAlmanac>(UGameplayStatics::LoadGameFromSlot(SlotName,0));
    if (!Book) Book = NewObject<UFishAlmanac>();
    Book->Slot = SlotName;
    return Book;
}

bool UFishAlmanac::HasCaught(int32 Index) const
{
    return Index>=0 && Index<LakeFish::Count && Caught.Contains(FName(LakeFish::Species[Index].Id));
}

int32 UFishAlmanac::Count() const
{
    int32 Total = 0;
    for (const auto& Entry : LakeFish::Species)
        if (Caught.Contains(FName(Entry.Id))) ++Total;
    return Total;
}

bool UFishAlmanac::RecordCatch(int32 Index)
{
    if (Index<0 || Index>=LakeFish::Count) return false;
    bool AlreadyCaught;
    Caught.Add(FName(LakeFish::Species[Index].Id),&AlreadyCaught);
    if (!AlreadyCaught)
    {
        bNextLevelUnlocked = Count()==LakeFish::Count;
        bDirty = true;
    }
    SaveIfDirty();
    return !AlreadyCaught;
}

void UFishAlmanac::SaveIfDirty()
{
    if (!bDirty) return;
    bDirty = !UGameplayStatics::SaveGameToSlot(this,Slot,0);
    if (bDirty) UE_LOG(LogTemp, Warning, TEXT("Could not save fish almanac to %s"), *Slot);
}
