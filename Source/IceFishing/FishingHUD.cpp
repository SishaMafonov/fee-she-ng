#include "DrillComponent.h"
#include "FishingFight.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"

void ADrillHUD::DrawFight(const FFishingFight& Fight)
{
    using Phase = FFishingFight::EPhase;
    if (Fight.Phase!=Phase::Biting && Fight.Phase!=Phase::Reeling && Fight.Phase!=Phase::Pulling) return;
    const float S = FMath::Min(Canvas->SizeY/900.f, Canvas->SizeX/1180.f);
    const float X = Canvas->SizeX*.5f-264*S, Y = Canvas->SizeY*.5f;
    const float Now = GetWorld()->TimeSeconds;
    const FLinearColor Ink(.006f,.023f,.042f), Rim(.09f,.23f,.27f), Mint(.08f,.96f,.53f);
    const FLinearColor White(.92f,.98f,1), Gold(1,.52f,.065f), Dim(.43f,.64f,.69f);
    const auto Rect = [&](float A, float B, float W, float H, FLinearColor C)
    {
        DrawRect(C,X+(A-W*.5f)*S,Y+(B-H*.5f)*S,W*S,H*S);
    };
    const auto Disc = [&](float A, float B, float R, FLinearColor C)
    {
        Canvas->K2_DrawPolygon(nullptr,{X+A*S,Y+B*S},{R*S,R*S},64,C);
    };
    const auto Label = [&](const FString& Text, float A, float B, float Size, FLinearColor C)
    {
        auto* Font = GEngine->GetLargeFont();
        float W,H;
        GetTextSize(Text,W,H,Font,S*Size);
        DrawText(Text,C,X+A*S-W*.5f,Y+B*S-H*.5f,Font,S*Size);
    };
    const auto Pill = [&](float A, float B, float W, float H, FLinearColor C)
    {
        Rect(A,B,W-H,H,C);
        Disc(A-(W-H)*.5f,B,H*.5f,C);
        Disc(A+(W-H)*.5f,B,H*.5f,C);
    };
    if (Fight.Phase == FFishingFight::EPhase::Biting)
    {
        constexpr float Range = 300.f;
        const float Progress = Fight.Sweep(Now);
        const float Marker = Range*(Progress-.5f);
        const float Band = Range*(Fight.BandEnd()-Fight.BandStart());
        const bool Hit = Fight.InTarget(Progress);
        Pill(0,-195,128,42,Ink);
        Label(TEXT("BITE!"),0,-196,1.96f,Gold);
        Rect(0,0,50,Range+16,Rim);
        Rect(0,0,46,Range+12,Ink);
        Rect(0,0,2,Range,Rim);
        for (int32 I=-15; I<=15; ++I)
        {
            const float Length = I%5 == 0 ? 13 : 6;
            for (float Side : {-1.f,1.f})
                Rect(Side*(21-Length*.5f),I*10,Length,2,I%5 == 0 ? Dim : Rim);
        }
        Rect(0,0,54,Band,Hit ? Mint : FLinearColor(.025f,.52f,.24f));
        Rect(0,-Band*.5f,58,2,Mint);
        Rect(0,Band*.5f,58,2,Mint);
        Pill(-114,0,140,38,Hit ? Mint : Ink);
        Label(Hit ? TEXT("CLICK!") : TEXT("Left click"),-114,0,1.55f,Hit ? Ink : Mint);
        Rect(0,Marker,74,9,Ink);
        Rect(0,Marker,70,5,Hit ? White : Gold);
        Disc(0,Marker,8,Ink);
        Disc(0,Marker,5,Hit ? White : Gold);
        Pill(0,200,230,42,Ink);
        Label(TEXT("Click in the green"),0,199,1.55f,White);
        return;
    }

    if (Fight.Phase==Phase::Pulling)
    {
        const float Left = FMath::Max(0.f,Fight.PullUntil-Now);
        const FLinearColor Clock = Left<=1.f ? FLinearColor(1,.24f,.1f) : Gold;
        Pill(0,0,164,164,Ink);
        const float Rise = 48*Fight.PullProgress;
        const float Tip = -25-Rise-5*FMath::Sin(10*Left);
        const auto Stroke = [&](float A, float B, float C, float D)
        {
            DrawLine(X+A*S,Y+B*S,X+C*S,Y+D*S,Mint,10*S);
        };
        Stroke(0,Tip,0,Tip+58);
        Stroke(-24,Tip+25,0,Tip);
        Stroke(24,Tip+25,0,Tip);
        Disc(0,Tip,5,Mint);
        Label(FString::Printf(TEXT("%.1f s"),Left),0,54,1.9f,Clock);
        Pill(0,118,354,56,Ink);
        Label(TEXT("Push forward or press R"),0,118,1.65f,White);
        Pill(0,164,306,14,Ink);
        Rect(-150+150*Left/Fight.PullSeconds,164,300*Left/Fight.PullSeconds,8,Clock);
        return;
    }

    if (Fight.ActiveReel)
    {
        using Pull = FFishingFight::EPull;
        const bool Warning = Fight.Resistance==Pull::Warning;
        const bool Surge = Fight.Resistance==Pull::Surge;
        const bool Ease = Warning || Surge || Fight.Tension>=75.f;
        const FLinearColor Alert(1,.27f,.10f);
        const auto Meter = [&](const TCHAR* Name, float Value, float Row, FLinearColor C)
        {
            Label(Name,-104,Row,1.26f,White);
            Rect(31,Row,153,13,Rim);
            Rect(-45+Value*.76f,Row,1.52f*Value,11,C);
            Label(FString::FromInt(FMath::RoundToInt(Value)),139,Row,1.32f,C);
        };
        Rect(0,0,368,208,Ink);
        Rect(-180,0,5,208,Ease ? Gold : Mint);
        Label(Warning ? TEXT("!   SURGE COMING") : Surge ? TEXT("!   STRONG PULL") :
            Fight.Resistance==Pull::Tired ? TEXT("PIKE   /   TIRED") : TEXT("PIKE   /   CALM"),
            0,-78,1.58f,Ease ? Gold : White);
        Meter(TEXT("Reeled"),Fight.Progress,-36,Mint);
        Meter(TEXT("Tension"),Fight.Tension,-4,Ease ? Alert : Gold);
        Meter(TEXT("Stamina"),Fight.Stamina,28,Dim);
        Rect(0,75,344,40,Ease ? Gold : Mint);
        Label(Ease ? (Fight.Held ? TEXT("RELEASE NOW") : TEXT("GIVE LINE")) :
            TEXT("HOLD TO REEL"),0,75,1.64f,Ink);
        return;
    }
    // The bar and number read the same integer that decides the catch.
    const FLinearColor Fill = Fight.Progress<=20 ? FLinearColor(1,.17f,.08f) : Mint;
    Rect(0,0,368,108,Ink);
    Rect(0,0,332,144,Ink);
    for (float Side : {-166.f,166.f})
        for (float Edge : {-54.f,54.f}) Disc(Side,Edge,18,Ink);
    Label(Fight.Held ? TEXT("REELING") : TEXT("REEL IN"),-99,-41,1.8f,Gold);
    Label(FString::Printf(TEXT("%d%%"),Fight.Progress),116,-41,2.1f,White);
    Pill(0,0,324,32,Rim);
    Pill(0,0,320,28,FLinearColor(.015f,.05f,.062f));
    const float Filled = 3.2f*Fight.Progress;
    Rect(-160+Filled*.5f,0,Filled,16,Fill);
    for (int32 I=1; I<10; ++I)
        Rect(-160+32*I,0,2,I==5 ? 16 : 8,Ink.CopyWithNewOpacity(.45f));
    Rect(-160+Filled,0,4,22,White);
    Label(Fight.Held ? TEXT("Keep holding!") : TEXT("Hold the left mouse button"),0,41,1.5f,White);
    if (Fight.Progress>=75)
    {
        Pill(0,107,368,46,Ink);
        Label(TEXT("At 100%, push forward or press R"),0,107,1.27f,Mint);
    }
}

void ADrillHUD::DrawFishingResult(const FString& Text, UTexture2D* Icon)
{
    TArray<FString> Lines;
    Text.ParseIntoArrayLines(Lines);
    if (!Lines.Num()) return;
    auto* Font = GEngine->GetLargeFont();
    const float Scale = FMath::Min(Canvas->SizeY/800.f,Canvas->SizeX/960.f);
    const FLinearColor Ink(.008f,.026f,.042f), Gold(1.f,.55f,.13f), Mint(.22f,.83f,.65f);
    const float Padding = 21*Scale, Row = 25*Scale;
    const auto Size = [Scale](int32 Index) { return Scale*(Index ? 1.48f : 1.94f); };
    float Width = 0;
    for (int32 I=0; I<Lines.Num(); ++I)
    {
        float W,H;
        GetTextSize(Lines[I],W,H,Font,Size(I));
        Width = FMath::Max(Width,W);
    }
    const float Badge = Icon ? 88*Scale : 0;
    const float Height = FMath::Max(Icon ? 94.f : 64.f,40.f+25*Lines.Num())*Scale;
    const float W = Width+2*Padding+Badge;
    const float X = (Canvas->SizeX-W)*.5f;
    const float Y = Canvas->SizeY*.94f-Height;
    const float R = 15*Scale;
    // Rounded message card, anchored above the bottom edge of the view.
    DrawRect(Ink,X+R,Y,W-2*R,Height);
    for (float Side : {X+R,X+W-R})
    {
        DrawRect(Ink,Side-R,Y+R,2*R,Height-2*R);
        for (float End : {Y+R,Y+Height-R})
            Canvas->K2_DrawPolygon(nullptr,{Side,End},{R,R},32,Ink);
    }
    const float Mid = Y+Height*.5f;
    if (Icon)
    {
        const float CX = X+53*Scale;
        Canvas->K2_DrawPolygon(nullptr,{CX,Mid},{37*Scale,37*Scale},48,Mint);
        Canvas->K2_DrawPolygon(nullptr,{CX,Mid},{35*Scale,35*Scale},48,FLinearColor(.025f,.077f,.094f));
        const float Aspect = float(Icon->GetSizeX())/Icon->GetSizeY();
        const float IW = FMath::Min(68.f,58.f*Aspect)*Scale;
        DrawTexture(Icon,CX-IW*.5f,Mid-IW*.5f/Aspect,IW,IW/Aspect,0,0,1,1);
    }
    const float Top = Mid-(Lines.Num()-1)*Row*.5f;
    for (int32 I=0; I<Lines.Num(); ++I)
    {
        float TW,TH;
        GetTextSize(Lines[I],TW,TH,Font,Size(I));
        DrawText(Lines[I],I ? FLinearColor::White : Gold,X+Padding+Badge,Top+I*Row-TH*.5f,Font,Size(I));
    }
}
