#include "SFishAlmanac.h"
#include "BackpackComponent.h"
#include "FishAlmanac.h"
#include "FishingComponent.h"
#include "LakeGameMode.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace
{
    constexpr int32 Columns = 5;
    constexpr int32 Rows = (LakeFish::Count+Columns-1)/Columns;
    constexpr int32 CloseButton = LakeFish::Count;
    const FVector2D PageSize(1160,264+226*Rows);
    const FSlateRect CloseRect(1084,42,1128,86);

    FSlateRect Card(int32 Index)
    {
        const float X = 32+222*(Index%Columns), Y = 128+226*(Index/Columns);
        return FSlateRect(X,Y,X+208,Y+212);
    }

    struct FAlmanacLayout
    {
        float Scale;
        FVector2D Offset;

        explicit FAlmanacLayout(const FGeometry& G)
        {
            Scale = FMath::Clamp((G.GetLocalSize()/PageSize).GetMin()*.94f,.01f,1.5f);
            Offset = (G.GetLocalSize()-PageSize*Scale)*.5f;
        }

        int32 Hit(const FGeometry& G,const FPointerEvent& E) const
        {
            const FVector2D P = (G.AbsoluteToLocal(E.GetScreenSpacePosition())-Offset)/Scale;
            if (CloseRect.ContainsPoint(P)) return CloseButton;
            for (int32 I=0; I<LakeFish::Count; ++I)
                if (Card(I).ContainsPoint(P)) return I;
            return INDEX_NONE;
        }
    };
}

FVector2D SFishAlmanac::ComputeDesiredSize(float) const { return PageSize; }

void SFishAlmanac::Construct(const FArguments& Args)
{
    Walker = Args._Walker;
    auto* Rod = Walker->Fishing;
    if (Rod->Almanac->HasCaught(Rod->SelectedFish())) Selected = Rod->SelectedFish();
    else
    {
        for (int32 I=0; I<LakeFish::Count; ++I)
            if (Rod->Almanac->HasCaught(I)) { Selected = I; break; }
    }
    for (const auto& Entry : LakeFish::Species)
    {
        auto& Brush = Art.Add(Entry.Id);
        Brush.SetResourceObject(Walker->Backpack->Art(Entry.Id));
        Brush.DrawAs = ESlateBrushDrawType::Image;
    }
    for (FName Name : {FName("Tile"),FName("Outline")})
    {
        auto& Brush = Art.Add(Name);
        Brush.SetResourceObject(Walker->Backpack->Art(Name));
        Brush.DrawAs = ESlateBrushDrawType::Box;
        Brush.ImageSize = FVector2D(56,56);
        Brush.Margin = FMargin(.18f);
    }
}

FReply SFishAlmanac::Activate(int32 Target)
{
    if (Walker.IsValid())
    {
        if (Target==CloseButton) Walker->Backpack->Close();
        else Walker->Fishing->PreviewFish(Target);
    }
    return FReply::Handled().ReleaseMouseCapture();
}

FReply SFishAlmanac::OnKeyDown(const FGeometry&,const FKeyEvent& E)
{
    const FKey Key = E.GetKey();
    if (!E.IsRepeat() && (Key==EKeys::P || Key==EKeys::Escape)) return Activate(CloseButton);
    if (!E.IsRepeat() && (Key==EKeys::Enter || Key==EKeys::SpaceBar)) return Activate(Selected);
    if (Key==EKeys::Right) Selected = (Selected+1)%LakeFish::Count;
    if (Key==EKeys::Left) Selected = (Selected+LakeFish::Count-1)%LakeFish::Count;
    if (Key==EKeys::Down && Selected+Columns<LakeFish::Count) Selected+=Columns;
    if (Key==EKeys::Up && Selected>=Columns) Selected-=Columns;
    return FReply::Handled();
}

FReply SFishAlmanac::OnMouseMove(const FGeometry& G,const FPointerEvent& E)
{
    // Synthetic Slate moves should not take selection back from the keyboard.
    if (E.GetCursorDelta().IsNearlyZero()) return FReply::Handled();
    const int32 Target = FAlmanacLayout(G).Hit(G,E);
    if (Target>=0 && Target<LakeFish::Count) Selected = Target;
    return FReply::Handled();
}

FReply SFishAlmanac::OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
    if (E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Handled();
    Pressed = FAlmanacLayout(G).Hit(G,E);
    if (Pressed>=0 && Pressed<LakeFish::Count) Selected = Pressed;
    return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SFishAlmanac::OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E)
{
    if (E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Handled();
    const int32 Target = Pressed;
    Pressed = INDEX_NONE;
    if (Target!=INDEX_NONE && Target==FAlmanacLayout(G).Hit(G,E)) return Activate(Target);
    return FReply::Handled().ReleaseMouseCapture();
}

void SFishAlmanac::OnMouseCaptureLost(const FCaptureLostEvent& E)
{
    Pressed = INDEX_NONE;
    SLeafWidget::OnMouseCaptureLost(E);
}

int32 SFishAlmanac::OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
    FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const
{
    if (!Walker.IsValid()) return Layer;
    const auto& Book = *Walker->Fishing->Almanac;
    const int32 Total = Book.Count();
    const bool Complete = Book.IsNextLevelUnlocked();
    const FAlmanacLayout Layout(G);
    auto Color = [](const TCHAR* Code) { return FLinearColor::FromSRGBColor(FColor::FromHex(Code)); };
    const auto Ink=Color(TEXT("0D2029")), Panel=Color(TEXT("193642")), Tile=Color(TEXT("224A56"));
    const auto White=Color(TEXT("FFF7DF")), Gold=Color(TEXT("FFB453")), Mint=Color(TEXT("80E2CD"));
    const auto Muted=Color(TEXT("B2CCD0")), Dim=Color(TEXT("8FA8AF")), Line=Color(TEXT("35535C"));
    const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    auto Paint = [&](float X,float Y,float W,float H) {
        return G.ToPaintGeometry(FVector2D(W,H),FSlateLayoutTransform(Layout.Scale,Layout.Offset+FVector2D(X,Y)*Layout.Scale));
    };
    auto Box = [&](float X,float Y,float W,float H,FLinearColor C,FName Name="Tile") {
        FSlateDrawElement::MakeBox(Out,++Layer,Paint(X,Y,W,H),&Art.FindChecked(Name),ESlateDrawEffect::None,C);
    };
    auto Text = [&](const FString& S,float X,float Y,int32 Size,FLinearColor C,bool Center=false,bool Bold=true) {
        const auto Font = FCoreStyle::GetDefaultFontStyle(Bold ? TEXT("Bold") : TEXT("Regular"),Size);
        if (Center) X -= Measure->Measure(S,Font).X*.5f;
        FSlateDrawElement::MakeText(Out,++Layer,Paint(X,Y,1,1),S,Font,ESlateDrawEffect::None,C);
    };
    auto Stroke = [&](float X,float Y,const TArray<FVector2D>& Points,FLinearColor C,float Width=2.f) {
        // Draw segments separately to keep the small icon corners square at fractional DPI.
        ++Layer;
        for (int32 I=1; I<Points.Num(); ++I)
            FSlateDrawElement::MakeLines(Out,Layer,Paint(X,Y,1,1),{Points[I-1],Points[I]},
                ESlateDrawEffect::None,C,true,Width);
    };
    auto Status = [&](float X,float Y,bool Caught) {
        if (Caught) Stroke(X,Y,{{1,10},{7,16},{19,3}},Mint,3);
        else
        {
            Stroke(X,Y,{{5,10},{5,5},{7,2},{13,2},{15,5},{15,10}},Dim);
            Stroke(X,Y,{{3,9},{17,9},{17,19},{3,19},{3,9}},Dim);
            Stroke(X,Y,{{10,13},{10,15}},Dim);
        }
    };

    FSlateDrawElement::MakeBox(Out,++Layer,G.ToPaintGeometry(),FCoreStyle::Get().GetBrush("WhiteBrush"),
        ESlateDrawEffect::None,FLinearColor(.006,.013,.017,.66));
    Box(0,0,PageSize.X,PageSize.Y,Ink);
    Box(0,0,PageSize.X,PageSize.Y,Line,"Outline");
    // Winter Lake crest, drawn at the same scale as the lettering.
    Box(32,28,92,72,Panel);
    Stroke(43,38,{{0,34},{18,10},{29,22},{44,1},{70,34},{0,34}},Mint,2.5f);
    Stroke(43,38,{{34,15},{43,12},{48,17},{54,14}},White);
    Stroke(43,38,{{8,42},{62,42}},Dim);
    Stroke(43,38,{{20,49},{50,49}},Dim);
    Text(TEXT("WINTER LAKE"),147,24,13,Gold);
    Text(TEXT("Fish almanac"),145,45,30,White);
    Text(FString::Printf(TEXT("%d / %d species caught"),Total,LakeFish::Count),752,30,18,Complete ? Mint : White);
    const float Step = 300.f/LakeFish::Count;
    for (int32 I=0; I<LakeFish::Count; ++I)
        Box(752+I*Step,76,Step-4,12,I<Total ? Mint : Line);
    Box(CloseRect.Left,CloseRect.Top,44,44,Pressed==CloseButton ? Tile : Panel);
    Stroke(1097,55,{{0,0},{18,18}},Muted,2.5f);
    Stroke(1097,55,{{18,0},{0,18}},Muted,2.5f);

    for (int32 I=0; I<LakeFish::Count; ++I)
    {
        const auto& Entry = LakeFish::Species[I];
        const bool Caught = Book.HasCaught(I);
        const auto R = Card(I);
        const float X=R.Left,Y=R.Top;
        Box(X,Y,208,212,Caught ? Tile : Panel);
        if (Selected==I) Box(X,Y,208,212,Gold,"Outline");
        Text(FString::Printf(TEXT("%02d"),I+1),X+15,Y+10,12,Caught ? Mint : Dim);
        Status(X+173,Y+11,Caught);
        FSlateDrawElement::MakeBox(Out,++Layer,Paint(X+26,Y+27,156,85),&Art.FindChecked(Entry.Id),
            Caught ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect,
            FLinearColor::White.CopyWithNewOpacity(Caught ? 1.f : .68f));
        Text(Entry.Label,X+104,Y+112,16,Caught ? White : Muted,true);
        Text(Entry.BaitList(),X+104,Y+143,11,Gold,true);
        if (Caught)
        {
            Stroke(X+60,Y+176,{{0,0},{0,12},{10,6},{0,0}},Mint);
            Text(TEXT("Animate"),X+114,Y+170,13,Mint,true);
        }
        else
        {
            Text(FString::Printf(TEXT("%.0f cm    /    Rod Lv. %d"),Entry.Length,Entry.MinRodLevel),
                X+104,Y+170,13,Dim,true,false);
        }
    }

    const float Bottom = PageSize.Y-130;
    Box(32,Bottom,1096,57,Panel);
    if (Complete) Text(TEXT("LAKE COMPLETE"),439,53,16,Mint);
    const auto& Entry = LakeFish::Species[Selected];
    const auto Best = Book.Record(Selected);
    const FString Stats = Best.LongestMM && Best.HeaviestG ?
        FString::Printf(TEXT("%s    /    %d landed    /    Longest %.1f cm    /    Heaviest %.3f kg"),
            Entry.Label,Best.Landed,Best.LongestMM*.1f,Best.HeaviestG*.001f) :
        Book.HasCaught(Selected) ? FString::Printf(TEXT("%s    /    Earlier catch    /    Size unknown"),Entry.Label) :
        FString::Printf(TEXT("%s    /    Rod Lv. %d    /    %s"),Entry.Label,Entry.MinRodLevel,*Entry.BaitList());
    Text(Stats,51,Bottom+15,15,Book.HasCaught(Selected) ? Mint : White);
    const auto* Lake = Walker->GetWorld()->GetAuthGameMode<ALakeGameMode>();
    if (Lake && Lake->HabitatTrial && Entry.Takes(EBait::Anchovies))
    {
        const TCHAR* Tip = Selected==8 ? TEXT("Beluga   /   Try anchovies by the eastern ridge") :
            Selected==4 ? TEXT("Pike   /   Try anchovies near Pine & Fin") :
            TEXT("Anglerfish   /   Try the eastern trench");
        Text(Tip,51,Bottom+57,12,Gold);
    }
    if (Book.HasUnsavedChanges()) Text(TEXT("Progress not saved"),917,Bottom+17,13,Gold);
    Text(TEXT("Arrow keys    Select"),34,Bottom+83,13,Muted);
    Text(TEXT("Click or Enter    Animate a caught fish"),580,Bottom+83,13,Muted,true);
    Text(TEXT("P or Esc    Close"),998,Bottom+83,13,Muted);
    return Layer;
}
