#include "SBackpack.h"
#include "FishSpecies.h"
#include "FishingComponent.h"
#include "LakeGameMode.h"
#include "Engine/Texture2D.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace
{
    const FVector2D CanvasSize(1000, 762);
    const FVector2D Grid(48, 140);
    constexpr float Cell = 54.f;
    const FSlateRect CloseBox(914, 35, 952, 73);
    const FSlateRect Essential(616, 594, 952, 677);

    struct FPackLayout
    {
        float Scale;
        FVector2D Offset;

        explicit FPackLayout(const FGeometry& G)
        {
            const FVector2D Room = G.GetLocalSize() / CanvasSize;
            Scale = FMath::Max(.01f, FMath::Min(1.25f, Room.GetMin() * .94f));
            Offset = (G.GetLocalSize() - CanvasSize * Scale) * .5f;
        }

        FVector2D Point(const FGeometry& G, const FPointerEvent& E) const
        {
            return (G.AbsoluteToLocal(E.GetScreenSpacePosition()) - Offset) / Scale;
        }
    };

    FIntPoint GridCell(FVector2D Position)
    {
        const auto P = (Position - Grid) / Cell;
        return FIntPoint(FMath::FloorToInt(P.X), FMath::FloorToInt(P.Y));
    }

    FLinearColor Color(const TCHAR* Hex)
    {
        return FLinearColor::FromSRGBColor(FColor::FromHex(Hex));
    }
}

void SBackpack::Construct(const FArguments& Args)
{
    Pack = Args._Backpack;
    for (FName Key : {FName("Panel"), FName("Cooler"), FName("Rod"), FName("RodDetail"),
                      FName("Rod2"), FName("RodDetail2"),
                      FName("Drill"), FName("DrillDetail"), FName("Tile"), FName("Outline"),
                      FName("BaitEmpty"), FName("Firework")})
    {
        FSlateBrush& Brush = Brushes.Add(Key);
        Brush.SetResourceObject(Pack->Art(Key));
        Brush.DrawAs = ESlateBrushDrawType::Image;
        if (Key == TEXT("Tile") || Key == TEXT("Outline"))
        {
            Brush.DrawAs = ESlateBrushDrawType::Box;
            Brush.ImageSize = FVector2D(56,56);
            Brush.Margin = FMargin(.18f);
        }
    }
    for (const auto& Type : LakeBait::Types)
    {
        auto& Brush = Brushes.Add(Type.Icon);
        Brush.SetResourceObject(Pack->Art(Type.Icon));
        Brush.DrawAs = ESlateBrushDrawType::Image;
    }
}

FIntPoint SBackpack::Destination() const
{
    FIntPoint CellPos = GridCell(Pointer) - GrabCell;
    // The full-length rod can only occupy a whole column.
    if (Selected == EPackItem::Rod && Pointer.Y >= Grid.Y && Pointer.Y < Grid.Y + Cell*FPackStorage::Side)
        CellPos.Y = 0;
    return CellPos;
}

FReply SBackpack::Dismiss()
{
    if (Pack.IsValid()) Pack->Close();
    return FReply::Handled().ReleaseMouseCapture();
}

FReply SBackpack::OnKeyDown(const FGeometry&, const FKeyEvent& E)
{
    if (E.GetKey() == EKeys::Escape || E.GetKey() == EKeys::B)
        return E.IsRepeat() ? FReply::Handled() : Dismiss();
    return FReply::Unhandled();
}

FReply SBackpack::OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E)
{
    Pointer = FPackLayout(G).Point(G,E);
    if (E.GetEffectingButton() == EKeys::RightMouseButton)
    {
        Held = Dragging = false;
        return FReply::Handled().ReleaseMouseCapture();
    }
    if (E.GetEffectingButton() != EKeys::LeftMouseButton || !Pack.IsValid()) return FReply::Handled();
    if (CloseBox.ContainsPoint(Pointer)) return Dismiss();
    if (Essential.ContainsPoint(Pointer))
    {
        Selected = EPackItem::Drill;
        return FReply::Handled();
    }
    const auto& Storage = Pack->Storage;
    const auto Hit = Storage.At(GridCell(Pointer));
    if (Hit == EPackItem::None) return FReply::Handled();
    Selected = Hit;
    SelectedStack = Hit == EPackItem::Bait ? Storage.BaitIndexAt(GridCell(Pointer)) : 0;
    Press = Pointer;
    GrabCell = GridCell(Pointer) - Storage.Bounds(Hit, SelectedStack).Min;
    Held = true;
    return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SBackpack::OnMouseMove(const FGeometry& G, const FPointerEvent& E)
{
    Pointer = FPackLayout(G).Point(G,E);
    if (Held && FVector2D::Distance(Press, Pointer) > 4) Dragging = true;
    return FReply::Handled();
}

FReply SBackpack::OnMouseButtonUp(const FGeometry& G, const FPointerEvent& E)
{
    if (E.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Handled();
    Pointer = FPackLayout(G).Point(G,E);
    if (Dragging && Pack.IsValid()) Pack->Storage.Move(Selected, Destination(), SelectedStack);
    if (Held && !Dragging && Pack.IsValid() && Selected==EPackItem::Bait &&
        Pack->Storage.BaitIndexAt(GridCell(Pointer))==SelectedStack)
        Pack->Storage.EquipBait(Pack->Storage.BaitStacks()[SelectedStack].Type);
    if (Held && Pack.IsValid()) CastChecked<ALakeWalker>(Pack->GetOwner())->Fishing->SaveCareer();
    Held = Dragging = false;
    return FReply::Handled().ReleaseMouseCapture();
}

void SBackpack::OnMouseCaptureLost(const FCaptureLostEvent& E)
{
    Held = Dragging = false;
    SLeafWidget::OnMouseCaptureLost(E);
}

int32 SBackpack::OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&,
    FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const
{
    if (!Pack.IsValid()) return Layer;
    const auto& Storage = Pack->Storage;
    const FPackLayout Layout(G);
    const auto White = Color(TEXT("F3F4EC"));
    const auto Muted = Color(TEXT("ABC5CD"));
    const auto Gold = Color(TEXT("FFB45F"));
    const auto Aqua = Color(TEXT("7CDBD2"));
    const auto PaintAt = [&](float X, float Y, float W, float H)
    {
        return G.ToPaintGeometry(FVector2D(W,H),
            FSlateLayoutTransform(Layout.Scale, Layout.Offset + FVector2D(X,Y)*Layout.Scale));
    };
    const auto Image = [&](FName Key, float X, float Y, float W, float H, FLinearColor Tint = FLinearColor::White)
    {
        FSlateDrawElement::MakeBox(Out, ++Layer, PaintAt(X,Y,W,H), &Brushes.FindChecked(Key),
            ESlateDrawEffect::None, Tint);
    };
    const auto Label = [&](const FString& Text, float X, float Y, int32 Size, FLinearColor Tint, bool Bold = true)
    {
        const auto Font = FCoreStyle::GetDefaultFontStyle(Bold ? TEXT("Bold") : TEXT("Regular"), Size);
        FSlateDrawElement::MakeText(Out, ++Layer, PaintAt(X,Y,1,1), Text, Font, ESlateDrawEffect::None, Tint);
    };
    FSlateDrawElement::MakeBox(Out, ++Layer, G.ToPaintGeometry(), FCoreStyle::Get().GetBrush("WhiteBrush"),
        ESlateDrawEffect::None, FLinearColor(.006f,.015f,.026f,.66f));
    Image("Panel", 0,0,1000,762);
    Label(TEXT("Backpack"), 102,29,30,White);
    Label(TEXT("WALLET"),668,46,12,Muted);
    Label(FPackStorage::Money(Storage.Balance()),754,38,19,Gold);
    if (CloseBox.ContainsPoint(Pointer)) Image("Outline",913,34,40,40,Gold);
    Label(TEXT("STORAGE"), 48,105,12,Muted);
    Label(FString::Printf(TEXT("%d / 100"), Storage.UsedCells()), 517,103,13,White);
    Label(TEXT("ITEM DETAILS"), 616,105,12,Muted);
    const auto& Stacks = Storage.BaitStacks();
    const auto DrawItem = [&](EPackItem Item, int32 Index, FIntPoint Pos, FLinearColor Border, float Opacity)
    {
        const auto Size = Storage.Bounds(Item, Index).Size();
        const float X = Grid.X + Pos.X*Cell, Y = Grid.Y + Pos.Y*Cell;
        const float W = Size.X*Cell-3, H = Size.Y*Cell-3;
        Image("Tile",X-1,Y-1,W+2,H+2,Color(TEXT("214451")).CopyWithNewOpacity(Opacity));
        Image("Tile",X-1,Y-1,W+2,H+2,Border.CopyWithNewOpacity(.1f*Opacity));
        Image("Outline",X-1,Y-1,W+2,H+2,Border.CopyWithNewOpacity(Opacity));
        const auto Tint = FLinearColor::White.CopyWithNewOpacity(Opacity);
        if (Item == EPackItem::Rod)
            Image(Pack->RodLevel>=2 ? "Rod2" : "Rod",X+1,Y+4,50,H-8,Tint);
        else if (Item == EPackItem::Firework)
        {
            Image("Firework",X+2,Y+2,47,47,Tint);
            Image("Tile",X+2,Y+2,15,17,Color(TEXT("091C26")).CopyWithNewOpacity(Opacity));
            Label(TEXT("1"),X+5,Y+1,11,Gold.CopyWithNewOpacity(Opacity));
        }
        else if (Item == EPackItem::Bait)
        {
            const auto& Stack = Stacks[Index];
            const int32 Count = Stack.Units;
            Image(Count ? LakeBait::Get(Stack.Type).Icon : TEXT("BaitEmpty"),X+5,Y+1,36,42,Tint);
            if (Count && Storage.EquippedBait()==Stack.Type)
            {
                Image("Tile",X+1,Y+1,15,17,Color(TEXT("091C26")).CopyWithNewOpacity(Opacity));
                FSlateDrawElement::MakeLines(Out,++Layer,PaintAt(X+2,Y+2,1,1),
                    {{1,7},{5,11},{12,3}},ESlateDrawEffect::None,Aqua.CopyWithNewOpacity(Opacity),true,2);
            }
            const float Badge = Count>=100 ? 41.f : Count>=10 ? 32.f : 24.f;
            Image("Tile",X+W-Badge,Y+H-19,Badge,19,Color(TEXT("091C26")).CopyWithNewOpacity(.96f*Opacity));
            Label(FString::Printf(TEXT("x%d"),Count),X+W-Badge+4,Y+H-19,11,
                  (Count ? White : Gold).CopyWithNewOpacity(Opacity));
        }
        else
            Image("Cooler",X+13,Y+6,133,93,Tint);
    };
    const auto DrawSlot = [&](EPackItem Item, int32 Index)
    {
        const auto Bounds = Storage.Bounds(Item, Index);
        if (!Bounds.Area()) return;
        const bool Current = Item == Selected && Index == SelectedStack;
        const bool Hover = Bounds.Contains(GridCell(Pointer)) && !Dragging;
        DrawItem(Item, Index, Bounds.Min, Current ? Gold : Hover ? White : Color(TEXT("568794")),
            Current && Dragging ? .28f : 1.f);
    };
    for (const auto Item : FPackStorage::SingleItems) DrawSlot(Item, 0);
    for (int32 I=0; I<Stacks.Num(); ++I) DrawSlot(EPackItem::Bait, I);

    const bool Cooler = Selected == EPackItem::Container;
    const bool Drill = Selected == EPackItem::Drill;
    const bool Bait = Selected == EPackItem::Bait && Stacks.IsValidIndex(SelectedStack);
    const EBait Type = Bait ? Stacks[SelectedStack].Type : Storage.EquippedBait();
    const bool Rocket = Selected == EPackItem::Firework;
    if (Cooler && Storage.Catch().Num())
    {
        // Dim the landscape behind the catch list so every row stays readable.
        FSlateDrawElement::MakeBox(Out,++Layer,PaintAt(617,141,336,198),
            FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Color(TEXT("0D2532")).CopyWithNewOpacity(.91f));
        FSlateDrawElement::MakeBox(Out,++Layer,PaintAt(783,161,1,152),
            FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Color(TEXT("315260")));
        int32 Index = 0;
        for (const auto& Entry : LakeFish::Species)
        {
            const FName Id(Entry.Id);
            const int32 Count = Storage.FishCount(Id);
            if (!Count) continue;
            const float X = 631+(Index/5)*163, Y = 163+(Index%5)*32;
            Label(FString::FromInt(Count),X,Y,12,Aqua);
            Label(Entry.Label,X+23,Y,12,White,false);
            ++Index;
        }
    }
    else if (Cooler) Image("Cooler",677,158,214,150);
    else if (Bait) Image(Stacks[SelectedStack].Units ? LakeBait::Get(Type).Icon : TEXT("BaitEmpty"),712,148,144,168);
    else if (Rocket) Image("Firework",695,149,178,178);
    else if (Drill) Image("DrillDetail",632,159,304,172);
    else Image(Pack->RodLevel>=2 ? "RodDetail2" : "RodDetail",616,140,336,198);

    Label(Rocket ? TEXT("Starburst rocket") : Bait ? LakeBait::Get(Type).Label : Drill ? TEXT("Ice drill") : Cooler ? TEXT("Fish container") :
          Pack->RodLevel==1 ? TEXT("Simple fishing rod") : TEXT("Fishing rod"),
          640,354,20,White);
    if (Rocket)
    {
        Label(TEXT("1   Place on snow or solid ice"),640,399,13,Muted,false);
        Label(TEXT("E   Light the 5-second fuse!"),640,421,12,Gold);
    }
    else if (Bait)
    {
        const bool Equipped = Type==Storage.EquippedBait() && Storage.BaitCount(Type);
        Label(Equipped ? TEXT("Equipped") : Storage.BaitCount(Type) ? TEXT("Click to equip") : TEXT("Empty"),
              832,364,11,Equipped ? Aqua : Gold);
        Label(LakeFish::Targets(Type),640,398,12,Muted,false);
    }
    else
        Label(Drill ? TEXT("Always carried with you.") : Cooler ? TEXT("Keeps your catch on the ice.") :
          TEXT("Hold left mouse to reel in."),640,399,13,Muted,false);
    if (Selected == EPackItem::Rod)
        Label(Pack->RodLevel==1 ? TEXT("Light fish only") : TEXT("Light and heavy fish"),640,421,12,Gold);
    if (Cooler && Storage.Catch().Num())
        Label(TEXT("Sell at the red hut for ")+FPackStorage::Money(Storage.CatchValue()),640,421,12,Gold);
    if (Rocket)
    {
        Label(TEXT("ROCKETS LEFT"),640,468,11,Muted);
        Label(TEXT("1"),640,492,16,Aqua);
    }
    else if (Bait)
    {
        const auto& Stack = Stacks[SelectedStack];
        const int32 Casts = Storage.BaitCount(Type);
        Label(Stack.Units ? FString::Printf(TEXT("%d per jar   /   %d %s left"),Storage.BaitPerJar,Casts,
            Casts==1 ? TEXT("cast") : TEXT("casts")) :
            FString(TEXT("Restock at Maya's red hut.")),640,421,12,Gold);
        Label(TEXT("BAIT IN CELL"),640,468,11,Muted);
        Label(FString::Printf(TEXT("%d / %d"),Stack.Units,Storage.BaitCapacity),640,492,16,Stack.Units ? Aqua : Gold);
        Label(TEXT("JARS"),812,468,11,Muted);
        Label(FString::Printf(TEXT("%d / %d"),Stack.JarCount(),Storage.JarsPerCell),812,492,16,White);
    }
    else if (Cooler)
    {
        Label(TEXT("FISH"),640,468,11,Muted);
        Label(FString::Printf(TEXT("%d / %d"), Storage.Catch().Num(), FPackStorage::FishCapacity),640,492,16,Aqua);
    }
    else
    {
        Label(TEXT("LEVEL"),640,468,11,Muted);
        Label(FString::FromInt(Drill ? Pack->DrillLevel : Pack->RodLevel),640,492,16,Aqua);
    }
    if (!Bait)
    {
        Label(Drill ? TEXT("SLOT") : TEXT("GRID SIZE"),812,468,11,Muted);
        const auto Size = Storage.Bounds(Selected).Size();
        Label(Drill ? FString(TEXT("Essential")) : FString::Printf(TEXT("%d \u00D7 %d"), Size.X, Size.Y),812,492,16,White);
    }

    Label(TEXT("ESSENTIALS"),616,560,12,Muted);
    Label(TEXT("Fixed"),904,558,12,Muted,false);
    if (Drill || Essential.ContainsPoint(Pointer))
        Image("Outline",615,593,338,85,Drill ? Gold : Muted);
    Image("Drill",628,612,82,47);
    Label(TEXT("Ice drill"),729,611,15,White);
    Label(FString::Printf(TEXT("Level %d"), Pack->DrillLevel),729,640,12,Gold);
    Label(Dragging ? TEXT("Release to place   \u2022   Right-click to cancel") : TEXT("Click to inspect or equip bait   \u2022   Drag to move"),
          76,709,12,Muted,false);
    Label(TEXT("B"),855,709,12,White);
    Label(TEXT("Close"),892,708,13,White,false);

    if (Dragging)
    {
        const auto Target = Destination();
        const bool Valid = Storage.CanMove(Selected, Target, SelectedStack);
        DrawItem(Selected, SelectedStack, Target, Valid ? Aqua : Color(TEXT("FF675C")), .85f);
    }
    return Layer;
}
