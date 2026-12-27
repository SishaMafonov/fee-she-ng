#pragma once

#include "Widgets/SLeafWidget.h"

class ALakeWalker;

class SFishAlmanac final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SFishAlmanac) {}
        SLATE_ARGUMENT(ALakeWalker*, Walker)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args);
    virtual bool SupportsKeyboardFocus() const override { return true; }
    virtual FVector2D ComputeDesiredSize(float) const override;
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry&, const FSlateRect&,
        FSlateWindowElementList&, int32, const FWidgetStyle&, bool) const override;
    virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent&) override;
    virtual FReply OnMouseMove(const FGeometry&, const FPointerEvent&) override;
    virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override;
    virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override;
    virtual void OnMouseCaptureLost(const FCaptureLostEvent&) override;

private:
    TWeakObjectPtr<ALakeWalker> Walker;
    TMap<FName,FSlateBrush> Art;
    int32 Selected = 0;
    int32 Pressed = INDEX_NONE;
    FReply Activate(int32 Target);
};
