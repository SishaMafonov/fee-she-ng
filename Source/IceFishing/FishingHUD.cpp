#include "DrillComponent.h"
#include "FishingFight.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

void ADrillHUD::DrawFight(const FFishingFight& Fight)
{
    const float S = FMath::Min(Canvas->SizeY/900.f, Canvas->SizeX/1180.f);
    const float X = Canvas->SizeX*.5f-246*S, Y = Canvas->SizeY*.5f;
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
    const FString Pace = FString::Printf(TEXT("Click every %g s or faster"),Fight.MaxGap);
    if (Fight.Phase == FFishingFight::EPhase::Biting)
    {
        constexpr float Range = 300.f;
        const float Progress = Fight.Sweep(Now);
        const float Marker = Range*(Progress-.5f);
        const float Band = Range*(Fight.TargetEnd-Fight.TargetStart);
        const bool Hit = Progress >= Fight.TargetStart && Progress <= Fight.TargetEnd;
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
        Pill(0,200,302,56,Ink);
        Label(TEXT("Hook in green"),0,188,1.42f,White);
        Label(TEXT("Then keep left-clicking"),0,211,1.22f,Dim);
        return;
    }

    // The outer ring counts down the entire fight. The short bar resets per click.
    const float Remaining = FMath::Max(0.f,Fight.HookedAt+Fight.FightSeconds-Now);
    const float Gap = Now-Fight.LastClick;
    const float Left = FMath::Clamp(1.f-Gap/Fight.MaxGap,0.f,1.f);
    Disc(0,-33,90,Ink);
    for (int32 I=0; I<60; ++I)
    {
        const float Angle = PI*2*I/60;
        const float DX = FMath::Sin(Angle)*S, DY = -FMath::Cos(Angle)*S;
        const float R = I%6==0 ? 68 : 73;
        DrawLine(X+DX*R,Y-33*S+DY*R,X+DX*82,Y-33*S+DY*82,
            I*Fight.FightSeconds < Remaining*60 ? Gold : Rim,4*S);
    }
    Label(TEXT("REEL IN"),0,-65,1.28f,Mint);
    // Draw the tenths display at native resolution, like a digital stopwatch.
    const auto Digit = [&](int32 Value, float A)
    {
        static constexpr uint8 Segments[] = {0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
        const uint8 Bits = Segments[Value];
        if (Bits&1)  Rect(A,-50,15,4,White);
        if (Bits&2)  Rect(A+9,-42,4,13,White);
        if (Bits&4)  Rect(A+9,-26,4,13,White);
        if (Bits&8)  Rect(A,-18,15,4,White);
        if (Bits&16) Rect(A-9,-26,4,13,White);
        if (Bits&32) Rect(A-9,-42,4,13,White);
        if (Bits&64) Rect(A,-34,15,4,White);
    };
    const int32 Tenths = FMath::CeilToInt(Remaining*10);
    const float Shift = Tenths>=100 ? 9 : 0;
    if (Tenths>=100) Digit(1,-36);
    Digit(Tenths/10%10,-18+Shift);
    Disc(Shift,-18,3,White);
    Digit(Tenths%10,18+Shift);
    Label(TEXT("SECONDS"),0,0,1.04f,Dim);
    Pill(0,118,264,94,Ink);
    Label(Pace,0,96,1.26f,White);
    Rect(0,123,192,12,Rim);
    const FLinearColor Cue = Left < .3f ? Gold : Mint;
    Rect(96*(Left-1),123,192*Left,12,Cue);
    Label(TEXT("Keep the bar filled"),0,148,1.22f,Cue);
}
