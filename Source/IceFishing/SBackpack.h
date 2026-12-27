#pragma once

#include "BackpackComponent.h"
#include "Widgets/SLeafWidget.h"

// All painting and hit testing use the same 1000 x 762 design coordinates.
class SBackpack final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SBackpack) {}
        SLATE_ARGUMENT(UBackpackComponent*, Backpack)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args);
    virtual bool SupportsKeyboardFocus() const override { return true; }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1000,762); }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry&, const FSlateRect&,
        FSlateWindowElementList&, int32, const FWidgetStyle&, bool) const override;
    virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent&) override;
    virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override;
    virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override;
    virtual FReply OnMouseMove(const FGeometry&, const FPointerEvent&) override;
    virtual void OnMouseCaptureLost(const FCaptureLostEvent&) override;

private:
    TWeakObjectPtr<UBackpackComponent> Pack;
    TMap<FName, FSlateBrush> Brushes;
    EPackItem Selected = EPackItem::Container;
    int32 SelectedStack = 0;
    FVector2D Pointer = FVector2D(-1,-1);
    FVector2D Press;
    FIntPoint GrabCell;
    bool Held = false;
    bool Dragging = false;
    FIntPoint Destination() const;
    FReply Dismiss();
};
