#include "BackpackComponent.h"
#include "SBackpack.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

FIntRect FPackStorage::Bounds(EPackItem Item) const
{
    switch (Item)
    {
        case EPackItem::Rod: return FIntRect(Rod, Rod + FIntPoint(1, Side));
        case EPackItem::Container: return FIntRect(Container, Container + FIntPoint(3, 2));
        case EPackItem::Bait: return FIntRect(Bait, Bait + FIntPoint(1, 1));
        default: return FIntRect(0, 0, 0, 0);
    }
}

EPackItem FPackStorage::At(FIntPoint Cell) const
{
    for (auto Item : {EPackItem::Rod, EPackItem::Container, EPackItem::Bait})
        if (Bounds(Item).Contains(Cell)) return Item;
    return EPackItem::None;
}

int32 FPackStorage::UsedCells() const
{
    return Bounds(EPackItem::Rod).Area() + Bounds(EPackItem::Container).Area() + Bounds(EPackItem::Bait).Area();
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
        default: return false;
    }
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

UBackpackComponent::UBackpackComponent()
{
    for (const TCHAR* Name : {TEXT("Panel"), TEXT("Cooler"), TEXT("Rod"), TEXT("RodDetail"),
                              TEXT("Drill"), TEXT("DrillDetail"), TEXT("Tile"), TEXT("Outline"),
                              TEXT("Bait"), TEXT("BaitEmpty")})
    {
        ConstructorHelpers::FObjectFinder<UTexture2D> Asset(*(FString(TEXT("/Game/Backpack/")) + Name));
        if (Asset.Succeeded()) Textures.Add(FName(Name), Asset.Object);
    }
}

void UBackpackComponent::Open(APlayerController* Player)
{
    auto* Client = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
    if (IsOpen() || !Client || !Player || !Player->IsLocalController()) return;
    User = Player;
    Viewport = Client;
    Window = SNew(SBackpack).Backpack(this);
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
