#include "FishAlmanac.h"
#include "FishSpecies.h"
#include "BackpackComponent.h"
#include "Kismet/GameplayStatics.h"

UFishAlmanac* UFishAlmanac::Load(const FString& SlotName, const FString& LegacySlot)
{
    const FString Source = !SlotName.IsEmpty() && UGameplayStatics::DoesSaveGameExist(SlotName,0) ?
        SlotName : LegacySlot;
    const bool Existing = !Source.IsEmpty() && UGameplayStatics::DoesSaveGameExist(Source,0);
    UFishAlmanac* Book = Existing ? Cast<UFishAlmanac>(UGameplayStatics::LoadGameFromSlot(Source,0)) : nullptr;
    if (!Book)
    {
        Book = NewObject<UFishAlmanac>();
        Book->bReadOnly = Existing;
    }
    Book->bReadOnly |= Book->CareerVersion>1;
    Book->Slot = SlotName;
    Book->bNextLevelUnlocked |= Book->Count()==LakeFish::Count;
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

FPersonalBest UFishAlmanac::Record(int32 Index) const
{
    return HasCaught(Index) ? PersonalBests.FindRef(FName(LakeFish::Species[Index].Id)) : FPersonalBest();
}

bool UFishAlmanac::RecordCatch(int32 Index, int32 LengthMM, int32 MassG, const UBackpackComponent* Pack)
{
    if (Index<0 || Index>=LakeFish::Count) return false;
    bool AlreadyCaught;
    Caught.Add(FName(LakeFish::Species[Index].Id),&AlreadyCaught);
    bNextLevelUnlocked |= Count()==LakeFish::Count;
    auto& Best = PersonalBests.FindOrAdd(FName(LakeFish::Species[Index].Id));
    ++Best.Landed;
    Best.LongestMM = FMath::Max(Best.LongestMM,LengthMM);
    Best.HeaviestG = FMath::Max(Best.HeaviestG,MassG);
    bDirty = true;
    // Keep the new record and any saleable fish in the same disk write.
    if (Pack) SavePack(*Pack);
    else SaveIfDirty();
    return !AlreadyCaught;
}

void UFishAlmanac::SavePack(const UBackpackComponent& Pack)
{
    const auto& Box = Pack.Storage;
    CareerVersion = 1;
    Wallet = Box.Cash;
    Finder = Box.Finder;
    RodLevel = Pack.RodLevel;
    DrillLevel = Pack.DrillLevel;
    Rod = Box.Rod;
    Container = Box.Container;
    Rocket = Box.Rocket;
    Fish = Box.Fish;
    EquippedBait = uint8(Box.ActiveBait);
    Jars.Reset();
    for (const auto& Stack : Box.Stacks)
    {
        FSavedJar Jar;
        Jar.Cell = Stack.Cell;
        Jar.Units = Stack.Units;
        Jar.Type = uint8(Stack.Type);
        Jars.Add(Jar);
    }
    bDirty = true;
    SaveIfDirty();
}

bool UFishAlmanac::RestorePack(UBackpackComponent& Pack)
{
    if (!CareerVersion || bReadOnly) return false;
    // Rebuild into temporary storage. Reject an incompatible snapshot without
    // overwriting it on exit or partially replacing the player's starting kit.
    bReadOnly = true;
    FPackStorage Box;
    if (Wallet<0 || RodLevel<1 || RodLevel>2 || DrillLevel!=1 || EquippedBait>=LakeBait::Count ||
        Fish.Num()>Box.FishCapacity || !Jars.Num() || Jars.Num()>Box.Side*Box.Side ||
        Jars[0].Type!=uint8(EBait::Worms)) return false;
    for (const FName Id : Fish)
    {
        bool Known = false;
        for (const auto& Entry : LakeFish::Species) Known |= Id==FName(Entry.Id);
        if (!Known) return false;
    }
    Box.Cash = Wallet;
    Box.Finder = Finder;
    Box.Rod = Rod;
    Box.Container = Container;
    Box.Rocket = Rocket;
    Box.ActiveBait = EBait(EquippedBait);
    Box.Fish = Fish;
    Box.Stacks.Reset();
    auto Fits = [](FIntPoint P,int32 W,int32 H)
    {
        return P.X>=0 && P.Y>=0 && P.X<=FPackStorage::Side-W && P.Y<=FPackStorage::Side-H;
    };
    if (!Fits(Rod,1,Box.Side) || !Fits(Container,3,2) ||
        (Rocket!=FIntPoint(-1,-1) && !Fits(Rocket,1,1))) return false;
    for (const auto& Jar : Jars)
    {
        if (Jar.Type>=LakeBait::Count || Jar.Units<0 || Jar.Units>Box.BaitCapacity ||
            (!Jar.Units && Box.Stacks.Num()) || !Fits(Jar.Cell,1,1)) return false;
        Box.Stacks.Add(FPackStorage::FBaitStack{Jar.Cell,Jar.Units,EBait(Jar.Type)});
    }
    int32 Occupied = 0;
    for (int32 I=0; I<Box.Side*Box.Side; ++I)
        if (Box.At({I%Box.Side,I/Box.Side})!=EPackItem::None) ++Occupied;
    if (Occupied!=Box.UsedCells()) return false;
    Pack.Storage = MoveTemp(Box);
    Pack.RodLevel = RodLevel;
    Pack.DrillLevel = DrillLevel;
    bReadOnly = false;
    return true;
}

void UFishAlmanac::SaveIfDirty()
{
    if (!bDirty || bReadOnly) return;
    bDirty = !Slot.IsEmpty() && !UGameplayStatics::SaveGameToSlot(this,Slot,0);
    if (bDirty) UE_LOG(LogTemp, Warning, TEXT("Could not save fish almanac to %s"), *Slot);
}
