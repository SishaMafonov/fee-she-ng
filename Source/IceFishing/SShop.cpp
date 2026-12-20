#include "SShop.h"
#include "FishingFight.h"
#include "FishSpecies.h"
#include "Engine/Texture2D.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace
{
    enum ETrade { CloseShop, Upgrade, Minus, Plus, Buy, SellAllFish, SellFirst };
    const FSlateRect Buttons[] = {
        FSlateRect(1022,30,1066,74), FSlateRect(52,328,422,375), FSlateRect(174,516,218,558),
        FSlateRect(281,516,325,558), FSlateRect(52,577,422,630), FSlateRect(716,610,1045,659)
    };

    FSlateRect Sale(int32 Row)
    {
        const float Top = 165+43*Row;
        return FSlateRect(946,Top,1044,Top+34);
    }

    int32 Hit(FVector2D P)
    {
        for (int32 I=0; I<UE_ARRAY_COUNT(Buttons); ++I)
            if (Buttons[I].ContainsPoint(P)) return I;
        for (int32 I=0; I<LakeFish::Count; ++I)
            if (Sale(I).ContainsPoint(P)) return SellFirst+I;
        return INDEX_NONE;
    }

    struct FShopLayout
    {
        float Scale;
        FVector2D Offset;
        explicit FShopLayout(const FGeometry& G)
        {
            const FVector2D Design(1100,760);
            Scale = FMath::Clamp((G.GetLocalSize()/Design).GetMin()*.94f,.01f,1.35f);
            Offset = (G.GetLocalSize()-Design*Scale)*.5f;
        }
        FVector2D Mouse(const FGeometry& G,const FPointerEvent& E) const
        {
            return (G.AbsoluteToLocal(E.GetScreenSpacePosition())-Offset)/Scale;
        }
    };
}

void SShop::Construct(const FArguments& Args)
{
    Pack = Args._Backpack;
    auto Add = [&](FName Name) {
        auto& Brush = Art.Add(Name);
        Brush.SetResourceObject(Pack->Art(Name));
        Brush.DrawAs = ESlateBrushDrawType::Image;
    };
    Add("Bait");
    Add("RodDetail2");
    Add("Tile");
    Add("Outline");
    for (const auto& Entry : LakeFish::Species) Add(Entry.Id);
    for (FName Name : {FName("Tile"),FName("Outline")})
    {
        auto& Brush = Art.FindChecked(Name);
        Brush.DrawAs = ESlateBrushDrawType::Box;
        Brush.ImageSize = FVector2D(56,56);
        Brush.Margin = FMargin(.18f);
    }
}

FReply SShop::Close()
{
    if (Pack.IsValid()) Pack->Close();
    return FReply::Handled().ReleaseMouseCapture();
}

FReply SShop::OnKeyDown(const FGeometry&,const FKeyEvent& E)
{
    if (!E.IsRepeat() && (E.GetKey()==EKeys::Escape || E.GetKey()==EKeys::E || E.GetKey()==EKeys::B))
        return Close();
    return FReply::Handled();
}

FReply SShop::OnMouseMove(const FGeometry& G,const FPointerEvent& E)
{
    Pointer = FShopLayout(G).Mouse(G,E);
    return FReply::Handled();
}

FReply SShop::OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
    if (E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Handled();
    Pointer = FShopLayout(G).Mouse(G,E);
    Pressed = Hit(Pointer);
    return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SShop::OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E)
{
    if (E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Handled();
    Pointer = FShopLayout(G).Mouse(G,E);
    const int32 Action = Pressed;
    Pressed = INDEX_NONE;
    if (Action!=INDEX_NONE && Action==Hit(Pointer) && Pack.IsValid())
    {
        if (Action==CloseShop) return Close();
        Trade(Action);
    }
    return FReply::Handled().ReleaseMouseCapture();
}

void SShop::OnMouseCaptureLost(const FCaptureLostEvent& E)
{
    Pressed = INDEX_NONE;
    SLeafWidget::OnMouseCaptureLost(E);
}

void SShop::Trade(int32 Action)
{
    auto& Box = Pack->Storage;
    Warning = false;
    Message.Reset();
    if (Action==Plus || Action==Minus)
    {
        Quantity = FMath::Clamp(Quantity+(Action==Plus ? 1 : -1),1,FMath::Max(1,Box.BaitStock()));
        return;
    }
    if (Action==Upgrade)
    {
        if (Pack->RodLevel>=2) return;
        if (Box.UpgradeRod(Pack->RodLevel)) Message = TEXT("Level 2 rod equipped! You can now land heavy fish.");
        else { Warning = true; Message = TEXT("Sell more fish to afford this rod."); }
    }
    else if (Action==Buy)
    {
        if (!Box.BaitStock()) return;
        if (Box.BuyJars(Quantity))
        {
            Message = FString::Printf(TEXT("Bait added to your backpack. You have %d jars."),Box.BaitCount());
            Quantity = 1;
        }
        else { Warning = true; Message = TEXT("Not enough money. Try fewer jars or sell a fish."); }
    }
    else
    {
        const int32 Paid = Action==SellAllFish ? Box.SellAll() : Box.SellOne(LakeFish::Species[Action-SellFirst].Id);
        if (Paid) Message = FString::Printf(TEXT("Sold!   +%s units added to your wallet."),*FPackStorage::Money(Paid));
    }
}

int32 SShop::OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
    FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const
{
    if (!Pack.IsValid()) return Layer;
    const auto& Box = Pack->Storage;
    const FShopLayout Layout(G);
    auto Color = [](const TCHAR* Code) { return FLinearColor::FromSRGBColor(FColor::FromHex(Code)); };
    const auto Ink=Color(TEXT("0D2029")), Panel=Color(TEXT("193642")), Tile=Color(TEXT("234653"));
    const auto White=Color(TEXT("FFF7DF")), Gold=Color(TEXT("FFB453")), Mint=Color(TEXT("80E2CD"));
    const auto Muted=Color(TEXT("B2CCD0")), Dim=Color(TEXT("72929A")), Line=Color(TEXT("35535C"));
    auto Paint = [&](float X,float Y,float W,float H) {
        return G.ToPaintGeometry(FVector2D(W,H),FSlateLayoutTransform(Layout.Scale,Layout.Offset+FVector2D(X,Y)*Layout.Scale));
    };
    auto Draw = [&](FName Name,float X,float Y,float W,float H,FLinearColor C=FLinearColor::White) {
        FSlateDrawElement::MakeBox(Out,++Layer,Paint(X,Y,W,H),&Art.FindChecked(Name),ESlateDrawEffect::None,C);
    };
    auto Text = [&](const FString& S,float X,float Y,int32 Size,FLinearColor C,bool Bold=true) {
        FSlateDrawElement::MakeText(Out,++Layer,Paint(X,Y,1,1),S,
            FCoreStyle::GetDefaultFontStyle(Bold ? TEXT("Bold") : TEXT("Regular"),Size),ESlateDrawEffect::None,C);
    };
    auto Button = [&](int32 Id,const FString& Title,FLinearColor C,bool Enabled,float Inset) {
        const auto R = Id>=SellFirst ? Sale(Id-SellFirst) : Buttons[Id];
        const bool Hover = Hit(Pointer)==Id;
        const float W=R.Right-R.Left,H=R.Bottom-R.Top;
        Draw("Tile",R.Left,R.Top,W,H,Enabled ? Hover ? White : C : Tile);
        if (Hover && !Enabled) Draw("Outline",R.Left,R.Top,W,H,Dim);
        Text(Title,R.Left+Inset,R.Top+H/2-(H<40 ? 10 : 12),H<40 ? 12 : 15,Enabled ? Ink : Muted);
    };
    FSlateDrawElement::MakeBox(Out,++Layer,G.ToPaintGeometry(),FCoreStyle::Get().GetBrush("WhiteBrush"),
        ESlateDrawEffect::None,FLinearColor(.006,.013,.017,.66));
    Draw("Tile",0,0,1100,760,Ink);
    Draw("Outline",0,0,1100,760,Line);
    Draw("Tile",33,28,74,51,Panel);
    Draw("Perch",39,35,62,34);
    Text(TEXT("Pine & Fin"),123,16,30,White);
    Text(TEXT("MAYA'S TACKLE SHOP"),125,62,11,Gold);
    Text(TEXT("WALLET"),722,45,12,Muted);
    Text(FPackStorage::Money(Box.Balance()),809,31,24,Gold);
    Button(CloseShop,TEXT("X"),Muted,true,15);
    Text(TEXT("SHOP SUPPLIES"),35,111,14,Muted);
    Draw("Tile",32,155,411,240,Panel);
    Draw("Tile",32,408,411,272,Panel);
    Draw("Tile",51,174,134,120,Tile);
    Draw("RodDetail2",51,193,134,76);
    Text(TEXT("Level 2 rod"),202,173,21,White);
    Text(TEXT("Lands heavy fish"),203,213,14,Mint,false);
    Text(FString::Printf(TEXT("Start at %d%%  /  +%d%% per click"),
        FFishingFight::StartForLevel(2),FFishingFight::PullForLevel(2)),203,242,12,Muted,false);
    Text(FPackStorage::Money(Box.RodPrice),203,272,17,Gold);
    const bool Owned = Pack->RodLevel>=2;
    Button(Upgrade,Owned ? TEXT("Equipped") : TEXT("Buy & equip"),Gold,!Owned && Box.Balance()>=Box.RodPrice,Owned ? 138 : 124);
    Draw("Bait",67,425,81,95);
    Text(TEXT("Jar of worms"),174,425,20,White);
    Text(FPackStorage::Money(Box.JarPrice)+TEXT(" each"),175,462,15,Gold);
    Text(FString::Printf(TEXT("In stock  x%d"),Box.BaitStock()),175,490,12,Muted);
    Text(TEXT("Quantity"),54,526,13,Muted);
    Button(Minus,TEXT("-"),Mint,Quantity>1,18);
    Text(FString::FromInt(Box.BaitStock() ? Quantity : 0),234,524,16,White);
    Button(Plus,TEXT("+"),Mint,Quantity<Box.BaitStock(),16);
    const int32 Cost = Quantity*Box.JarPrice;
    Button(Buy,Box.BaitStock() ? TEXT("Buy bait    /    ")+FPackStorage::Money(Cost) : FString(TEXT("Sold out")),
        Gold,Box.BaitStock()>0 && Cost<=Box.Balance(),Box.BaitStock() ? 94 : 144);
    Text(FString::Printf(TEXT("In backpack   x%d"),Box.BaitCount()),55,640,13,Muted);
    Draw("Tile",460,100,608,580,Panel);
    Text(TEXT("SELL YOUR CATCH"),482,116,14,White);
    Text(TEXT("EACH"),737,119,11,Muted);
    Text(TEXT("HELD"),863,119,11,Muted);
    for (int32 I=0; I<LakeFish::Count; ++I)
    {
        const auto& Entry = LakeFish::Species[I];
        const int32 Count = Box.FishCount(Entry.Id);
        const float Y = 165+43*I;
        if (!(I%2)) Draw("Tile",471,Y-4,586,42,Ink.CopyWithNewOpacity(.45f));
        Draw(Entry.Id,481,Y-1,65,36);
        Text(Entry.Label,559,Y+6,13,Count ? White : Muted);
        Text(FPackStorage::Money(Entry.PriceCents()),737,Y+6,13,Gold);
        Text(FString::Printf(TEXT("x%d"),Count),867,Y+6,13,Count ? White : Dim);
        Button(SellFirst+I,TEXT("Sell 1"),Mint,Count>0,29);
    }
    Text(FString::Printf(TEXT("%d / %d fish"),Box.Catch().Num(),Box.FishCapacity),484,621,16,White);
    const int32 Total = Box.CatchValue();
    Button(SellAllFish,TEXT("Sell all    /    ")+FPackStorage::Money(Total),Mint,Total>0,71);
    Text(Message.IsEmpty() ? FString(TEXT("Maya    /    Welcome in! I buy fresh fish from the lake.")) : Message,
        37,708,15,Warning ? Gold : Mint);
    Text(TEXT("Esc    Close"),944,709,13,Muted);
    return Layer;
}
