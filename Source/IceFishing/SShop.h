#pragma once

#include "BackpackComponent.h"
#include "Widgets/SLeafWidget.h"

class SShop final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SShop) {}
        SLATE_ARGUMENT(UBackpackComponent*, Backpack)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args);
    virtual bool SupportsKeyboardFocus() const override { return true; }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1100,760); }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry&, const FSlateRect&,
        FSlateWindowElementList&, int32, const FWidgetStyle&, bool) const override;
    virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent&) override;
    virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override;
    virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override;
    virtual FReply OnMouseMove(const FGeometry&, const FPointerEvent&) override;
    virtual void OnMouseCaptureLost(const FCaptureLostEvent&) override;

private:
    TWeakObjectPtr<UBackpackComponent> Pack;
    TMap<FName,FSlateBrush> Art;
    FVector2D Pointer = FVector2D(-1,-1);
    int32 Pressed = INDEX_NONE;
    int32 Quantity = 1;
    EBait SelectedBait = EBait::Worms;
    FString Message;
    bool Warning = false;
    bool ShowFinder = false;
    FReply Close();
    void Trade(int32 Action);
};
