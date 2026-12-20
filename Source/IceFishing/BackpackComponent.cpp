#include "BackpackComponent.h"
#include "SBackpack.h"
#include "SShop.h"
#include "FishSpecies.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

const EPackItem FPackStorage::GridItems[] = {
    EPackItem::Rod, EPackItem::Container, EPackItem::Bait, EPackItem::Firework
};

FIntRect FPackStorage::Bounds(EPackItem Item) const
{
    switch (Item)
    {
        case EPackItem::Rod: return FIntRect(Rod, Rod + FIntPoint(1, Side));
        case EPackItem::Container: return FIntRect(Container, Container + FIntPoint(3, 2));
        case EPackItem::Bait: return FIntRect(Bait, Bait + FIntPoint(1, 1));
        case EPackItem::Firework: return HasFirework() ? FIntRect(Rocket, Rocket + FIntPoint(1, 1)) : FIntRect(0,0,0,0);
        default: return FIntRect(0, 0, 0, 0);
    }
}

EPackItem FPackStorage::At(FIntPoint Cell) const
{
    for (auto Item : GridItems)
        if (Bounds(Item).Contains(Cell)) return Item;
    return EPackItem::None;
}

int32 FPackStorage::UsedCells() const
{
    int32 Used = 0;
    for (auto Item : GridItems) Used += Bounds(Item).Area();
    return Used;
}

bool FPackStorage::CanMove(EPackItem Item, FIntPoint Cell) const
{
    const FIntPoint Size = Bounds(Item).Size();
    if (Size.X <= 0 || Cell.X < 0 || Cell.Y < 0 ||
        Cell.X > Side - Size.X || Cell.Y > Side - Size.Y) return false;
    for (int32 Y = Cell.Y; Y < Cell.Y + Size.Y; ++Y)
        for (int32 X = Cell.X; X < Cell.X + Size.X; ++X)
        {
            const auto Occupant = At(FIntPoint(X, Y));
            if (Occupant != EPackItem::None && Occupant != Item) return false;
        }
    return true;
}

bool FPackStorage::Move(EPackItem Item, FIntPoint Cell)
{
    if (!CanMove(Item, Cell)) return false;
    switch (Item)
    {
        case EPackItem::Rod: Rod = Cell; break;
        case EPackItem::Container: Container = Cell; break;
        case EPackItem::Bait: Bait = Cell; break;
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

bool FPackStorage::UseBait()
{
    if (Jars <= 0) return false;
    --Jars;
    return true;
}

bool FPackStorage::StoreFish(FName Species)
{
    if (Species.IsNone() || Fish.Num() >= FishCapacity) return false;
    Fish.Add(Species);
    return true;
}

bool FPackStorage::BuyJars(int32 Count)
{
    if (Count<1 || Count>Stock || Count*JarPrice>Cash) return false;
    Cash -= Count*JarPrice;
    Stock -= Count;
    Jars += Count;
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
                              TEXT("Bait"), TEXT("BaitEmpty"), TEXT("Rod2"), TEXT("RodDetail2"), TEXT("Firework")})
    {
        ConstructorHelpers::FObjectFinder<UTexture2D> Asset(*(FString(TEXT("/Game/Backpack/")) + Name));
        if (Asset.Succeeded()) Textures.Add(FName(Name), Asset.Object);
    }
    for (const auto& Entry : LakeFish::Species)
    {
        const FString Name = FString(TEXT("Icon")) + Entry.Id;
        ConstructorHelpers::FObjectFinder<UTexture2D> Asset(*(FString(TEXT("/Game/Backpack/")) + Name));
        if (Asset.Succeeded()) Textures.Add(FName(Entry.Id),Asset.Object);
    }
}

void UBackpackComponent::Open(APlayerController* Player, bool Catalogue)
{
    auto* Client = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
    if (IsOpen() || !Client || !Player || !Player->IsLocalController()) return;
    User = Player;
    Viewport = Client;
    if (Catalogue) Window = SNew(SShop).Backpack(this);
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
