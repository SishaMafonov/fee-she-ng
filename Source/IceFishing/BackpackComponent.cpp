#include "BackpackComponent.h"
#include "SBackpack.h"
#include "SFishAlmanac.h"
#include "SShop.h"
#include "LakeGameMode.h"
#include "FishingComponent.h"
#include "FishSpecies.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

const EPackItem FPackStorage::SingleItems[] = {
    EPackItem::Rod, EPackItem::Container, EPackItem::Firework
};

#if !UE_BUILD_SHIPPING
void FPackStorage::SetTrialKit(int32 Wallet, EBait Type, int32 Units)
{
    *this = FPackStorage();
    Cash = FMath::Clamp(Wallet,0,1000000)*100;
    ActiveBait = Type;
    Stacks[0].Units = 0;
    if (Type!=EBait::Worms && Units>0) Stacks.Add(FBaitStack{FIntPoint(6,0),0,Type});
    Stacks.Last().Units = FMath::Clamp(Units,0,BaitCapacity);
}
#endif

FIntRect FPackStorage::Bounds(EPackItem Item, int32 Stack) const
{
    switch (Item)
    {
        case EPackItem::Rod: return FIntRect(Rod, Rod + FIntPoint(1, Side));
        case EPackItem::Container: return FIntRect(Container, Container + FIntPoint(3, 2));
        case EPackItem::Bait: return Stacks.IsValidIndex(Stack)
            ? FIntRect(Stacks[Stack].Cell, Stacks[Stack].Cell + FIntPoint(1, 1)) : FIntRect(0,0,0,0);
        case EPackItem::Firework: return HasFirework() ? FIntRect(Rocket, Rocket + FIntPoint(1, 1)) : FIntRect(0,0,0,0);
        default: return FIntRect(0, 0, 0, 0);
    }
}

EPackItem FPackStorage::At(FIntPoint Cell) const
{
    for (auto Item : SingleItems)
        if (Bounds(Item).Contains(Cell)) return Item;
    return BaitIndexAt(Cell) == INDEX_NONE ? EPackItem::None : EPackItem::Bait;
}

int32 FPackStorage::UsedCells() const
{
    int32 Used = Stacks.Num();
    for (auto Item : SingleItems) Used += Bounds(Item).Area();
    return Used;
}

bool FPackStorage::CanMove(EPackItem Item, FIntPoint Cell, int32 Stack) const
{
    const FIntRect From = Bounds(Item, Stack);
    const FIntPoint Size = From.Size();
    if (Size.X <= 0 || Cell.X < 0 || Cell.Y < 0 ||
        Cell.X > Side - Size.X || Cell.Y > Side - Size.Y) return false;
    for (int32 Y = Cell.Y; Y < Cell.Y + Size.Y; ++Y)
        for (int32 X = Cell.X; X < Cell.X + Size.X; ++X)
        {
            const FIntPoint Target(X, Y);
            if (!From.Contains(Target) && At(Target) != EPackItem::None) return false;
        }
    return true;
}

bool FPackStorage::Move(EPackItem Item, FIntPoint Cell, int32 Stack)
{
    if (!CanMove(Item, Cell, Stack)) return false;
    switch (Item)
    {
        case EPackItem::Rod: Rod = Cell; break;
        case EPackItem::Container: Container = Cell; break;
        case EPackItem::Bait: Stacks[Stack].Cell = Cell; break;
        case EPackItem::Firework: Rocket = Cell; break;
        default: return false;
    }
    return true;
}

bool FPackStorage::UseFirework()
{
    if (!HasFirework()) return false;
    Rocket = FIntPoint(-1,-1);
    return true;
}

int32 FPackStorage::BaitIndexAt(FIntPoint Cell) const
{
    return Stacks.IndexOfByPredicate([Cell](const FBaitStack& Stack) { return Stack.Cell == Cell; });
}

int32 FPackStorage::BaitCount(EBait Type) const
{
    int32 Total = 0;
    for (const auto& Stack : Stacks) if (Stack.Type==Type) Total += Stack.Units;
    return Total;
}

int32 FPackStorage::JarCount(EBait Type) const
{
    int32 Total = 0;
    for (const auto& Stack : Stacks) if (Stack.Type==Type) Total += Stack.JarCount();
    return Total;
}

int32 FPackStorage::JarsAvailable(EBait Type) const
{
    int32 Room = (Side*Side - UsedCells())*JarsPerCell;
    for (const auto& Stack : Stacks)
        if (Stack.Type==Type) Room += JarsPerCell - Stack.JarCount();
    return FMath::Min(JarStock(Type),Room);
}

bool FPackStorage::EquipBait(EBait Type)
{
    if (!BaitCount(Type)) return false;
    ActiveBait = Type;
    return true;
}

bool FPackStorage::HasOtherBait() const
{
    for (const auto& Stack : Stacks)
        if (Stack.Type!=ActiveBait && Stack.Units) return true;
    return false;
}

bool FPackStorage::CycleBait()
{
    for (int32 Step=1; Step<LakeBait::Count; ++Step)
        if (EquipBait(EBait((int32(ActiveBait)+Step)%LakeBait::Count))) return true;
    return false;
}

bool FPackStorage::UseBait()
{
    // Spend the newest matching stack first. Keep the starter jar for restocking.
    for (int32 I=Stacks.Num()-1; I>=0; --I)
    {
        auto& Stack = Stacks[I];
        if (Stack.Type!=ActiveBait || !Stack.Units) continue;
        if (--Stack.Units==0 && I>0) Stacks.RemoveAt(I);
        return true;
    }
    return false;
}

bool FPackStorage::StoreFish(FName Species)
{
    if (Species.IsNone() || Fish.Num() >= FishCapacity) return false;
    Fish.Add(Species);
    return true;
}

bool FPackStorage::BuyJars(int32 Count, EBait Type)
{
    if (Type>=EBait::Count || Count<1 || Count>JarsAvailable(Type)) return false;
    const int32 Cost = Count*LakeBait::Get(Type).JarPrice;
    if (Cost>Cash) return false;
    const bool Empty = !BaitCount();
    int32 Remaining = Count;
    for (auto& Stack : Stacks)
    {
        if (Stack.Type!=Type) continue;
        const int32 Added = FMath::Min(Remaining, JarsPerCell - Stack.JarCount());
        Stack.Units += Added*BaitPerJar;
        Remaining -= Added;
        if (!Remaining) break;
    }
    for (int32 I=0; Remaining && I<Side*Side; ++I)
    {
        const FIntPoint Cell(I%Side, I/Side);
        if (At(Cell) != EPackItem::None) continue;
        const int32 Added = FMath::Min(Remaining, JarsPerCell);
        Stacks.Add(FBaitStack{Cell, Added*BaitPerJar, Type});
        Remaining -= Added;
    }
    check(Remaining == 0);
    Cash -= Cost;
    StockJars[int32(Type)] -= Count;
    if (Empty) ActiveBait = Type;
    return true;
}

bool FPackStorage::BuyFinder(int32 Level)
{
    if (Level<2 || Finder || Cash<FinderPrice) return false;
    Cash -= FinderPrice;
    Finder = true;
    return true;
}

bool FPackStorage::NeedsWorms() const
{
    if (BaitCount() || HasOtherBait() || CatchValue()) return false;
    for (int32 I=0; I<LakeBait::Count; ++I)
        if (StockJars[I]>0 && Cash>=LakeBait::Types[I].JarPrice) return false;
    return true;
}

bool FPackStorage::ClaimWorms()
{
    if (!NeedsWorms()) return false;
    check(Stacks.Num()==1 && Stacks[0].Type==EBait::Worms);
    Stacks[0].Units = 3;
    ActiveBait = EBait::Worms;
    return true;
}

bool FPackStorage::UpgradeRod(int32& Level)
{
    if (Level!=1 || Cash<RodPrice) return false;
    Cash -= RodPrice;
    Level = 2;
    return true;
}

int32 FPackStorage::FishCount(FName Species) const
{
    int32 Count = 0;
    for (FName Id : Fish) if (Id==Species) ++Count;
    return Count;
}

int32 FPackStorage::CatchValue() const
{
    int32 Total = 0;
    for (const auto& Entry : LakeFish::Species)
        Total += FishCount(Entry.Id)*Entry.PriceCents();
    return Total;
}

int32 FPackStorage::SellOne(FName Species)
{
    for (const auto& Entry : LakeFish::Species)
    {
        if (Species==FName(Entry.Id) && Fish.RemoveSingle(Species))
        {
            Cash += Entry.PriceCents();
            return Entry.PriceCents();
        }
    }
    return 0;
}

int32 FPackStorage::SellAll()
{
    const int32 Total = CatchValue();
    if (Total)
    {
        for (const auto& Entry : LakeFish::Species) Fish.Remove(FName(Entry.Id));
        Cash += Total;
    }
    return Total;
}

UBackpackComponent::UBackpackComponent()
{
    for (const TCHAR* Name : {TEXT("Panel"), TEXT("Cooler"), TEXT("Rod"), TEXT("RodDetail"),
                              TEXT("Drill"), TEXT("DrillDetail"), TEXT("Tile"), TEXT("Outline"),
                              TEXT("BaitEmpty"), TEXT("Rod2"), TEXT("RodDetail2"), TEXT("Firework")})
    {
        ConstructorHelpers::FObjectFinder<UTexture2D> Asset(*(FString(TEXT("/Game/Backpack/")) + Name));
        if (Asset.Succeeded()) Textures.Add(FName(Name), Asset.Object);
    }
    for (const auto& Type : LakeBait::Types)
    {
        ConstructorHelpers::FObjectFinder<UTexture2D> Asset(*(FString(TEXT("/Game/Backpack/")) + Type.Icon));
        if (Asset.Succeeded()) Textures.Add(FName(Type.Icon),Asset.Object);
    }
    for (const auto& Entry : LakeFish::Species)
    {
        const FString Name = FString(TEXT("Icon")) + Entry.Id;
        ConstructorHelpers::FObjectFinder<UTexture2D> Asset(*(FString(TEXT("/Game/Backpack/")) + Name));
        if (Asset.Succeeded()) Textures.Add(FName(Entry.Id),Asset.Object);
    }
}

void UBackpackComponent::Open(APlayerController* Player, EPanel Panel)
{
    auto* Client = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
    if (IsOpen() || !Client || !Player || !Player->IsLocalController()) return;
    User = Player;
    Viewport = Client;
    CurrentPanel = Panel;
    if (Panel==EPanel::Catalogue)
    {
        auto* Walker = CastChecked<ALakeWalker>(GetOwner());
        Walker->Fishing->Journal.Event(TEXT("shop_open"),*this,Walker->GetActorLocation());
    }
    if (Panel==EPanel::Almanac) Window = SNew(SFishAlmanac).Walker(CastChecked<ALakeWalker>(GetOwner()));
    else if (Panel==EPanel::Catalogue) Window = SNew(SShop).Backpack(this);
    else Window = SNew(SBackpack).Backpack(this);
    Client->AddViewportWidgetContent(Window.ToSharedRef(), 20);
    Player->SetIgnoreMoveInput(true);
    Player->SetIgnoreLookInput(true);
    Player->bShowMouseCursor = true;
    FInputModeGameAndUI Mode;
    Mode.SetWidgetToFocus(Window).SetHideCursorDuringCapture(false)
        .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    Player->SetInputMode(Mode);
}

void UBackpackComponent::Close()
{
    if (!IsOpen()) return;
    if (CurrentPanel==EPanel::Catalogue)
    {
        auto* Walker = CastChecked<ALakeWalker>(GetOwner());
        Walker->Fishing->Journal.Event(TEXT("shop_close"),*this,Walker->GetActorLocation());
    }
    if (Viewport.IsValid()) Viewport->RemoveViewportWidgetContent(Window.ToSharedRef());
    if (APlayerController* Player = User.Get())
    {
        Player->SetIgnoreLookInput(false);
        Player->SetIgnoreMoveInput(false);
        Player->bShowMouseCursor = false;
        if (Viewport.IsValid()) Player->SetInputMode(FInputModeGameOnly());
    }
    Window.Reset();
    User.Reset();
    Viewport.Reset();
}

void UBackpackComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    Close();
    Super::EndPlay(Reason);
}
