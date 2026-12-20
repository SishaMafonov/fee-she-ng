#include "DrillComponent.h"
#include "FireworkComponent.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"

namespace
{
    // Use the full halo for a point and stretch its middle slice for a trail.
    // The projected embers all share one additive canvas batch.
    struct FEmbers
    {
        TArray<FCanvasUVTri> Triangles;

        void Quad(FVector2D A, FVector2D B, FVector2D Side, FLinearColor C, float Margin)
        {
            FCanvasUVTri T;
            T.V0_Color = T.V1_Color = T.V2_Color = (C*C.A).CopyWithNewOpacity(1);
            T.V0_Pos = A-Side; T.V0_UV = {Margin,0};
            T.V1_Pos = A+Side; T.V1_UV = {Margin,1};
            T.V2_Pos = B+Side; T.V2_UV = {1-Margin,1};
            Triangles.Add(T);
            T.V1_Pos = B-Side; T.V1_UV = {1-Margin,0};
            Triangles.Add(T);
        }

        void Glow(FVector P, float Radius, FLinearColor Color)
        {
            if (P.Z <= 0 || Color.A <= 0) return;
            Quad({P.X-Radius,P.Y},{P.X+Radius,P.Y},{0,Radius},Color,0);
        }

        void Trail(FVector A, FVector B, float Width, FLinearColor Color)
        {
            if (A.Z <= 0 || B.Z <= 0 || Color.A <= 0) return;
            const FVector2D Normal = FVector2D(A.Y-B.Y,B.X-A.X).GetSafeNormal();
            Quad(FVector2D(A),FVector2D(B),Normal*Width,Color,.5f);
        }
    };
}

void ADrillHUD::DrawFirework(const UFireworkComponent& Show)
{
    if (!Show.Spark) return;
    const float Age = GetWorld()->TimeSeconds-Show.LitAt;
    const float Flight = Age-Show.FuseTime;
    const float Burst = Flight-Show.FlightTime;
    const float S = Canvas->SizeY/720.f;
    const float X = Canvas->SizeX*.5f, Y = Canvas->SizeY*.15f;
    const FLinearColor Gold(1,.44f,.055f), Hot(1,.84f,.47f), Scarlet(1,.034f,.015f), Mint(.44f,1,.48f);
    const float Dusk = (.65f*FMath::SmoothStep(0.f,Show.FuseTime,Age)+.35f*FMath::SmoothStep(0.f,.85f,Flight))*
        (1-FMath::SmoothStep(2.4f,Show.BloomTime,Burst));
    DrawRect(FLinearColor(.002f,.006f,.021f,.993f*Dusk),0,0,Canvas->SizeX,Canvas->SizeY);

    FEmbers Sparks;
    FRandomStream Random(757);
    if (Flight < 0 && Show.Rocket)
    {
        const float Remaining = -Flight;
        const float Pulse = FMath::Frac(Remaining);
        const FLinearColor Ink(.008f,.025f,.039f);
        Canvas->K2_DrawPolygon(nullptr,{X,Y},{45*S,45*S},64,Gold);
        Canvas->K2_DrawPolygon(nullptr,{X,Y},{42*S,42*S},64,Ink);
        const FString Text = FString::Printf(TEXT("T-%d"),FMath::CeilToInt(Remaining));
        auto* Font = GEngine->GetLargeFont();
        float W,H;
        const float Scale = (2.25f+.3f*Pulse*Pulse)*S;
        GetTextSize(Text,W,H,Font,Scale);
        DrawText(Text,Hot,X-W*.5f,Y-H*.5f,Font,Scale);
        const FVector Fuse = Show.Rocket->GetComponentTransform().TransformPosition({-10,16,15});
        Sparks.Glow(Project(Fuse),36*S,Gold);
        Sparks.Glow(Project(Fuse),12*S,Hot);
        for (int32 I=0; I<34; ++I)
        {
            const float T = FMath::Frac(4*Age+Random.FRand());
            const FVector Travel = Random.VRand()*Random.FRandRange(8,27)+FVector(0,0,10);
            const FVector P = Fuse+Travel*T-FVector(0,0,15*T*T);
            Sparks.Trail(Project(P),Project(P-Travel*.14f),2.1f*S,Gold.CopyWithNewOpacity(1-T));
            Sparks.Glow(Project(P),3.7f*S,Hot.CopyWithNewOpacity(1-T));
        }
    }
    else if (Burst < .8f)
    {
        FVector Previous = Project(Show.Position(Flight)+FVector(0,0,18));
        for (int32 I=0; I<65; ++I)
        {
            const float Delay = I*.013f;
            if (Delay>Flight || Delay<Burst) continue;
            const FVector P = Show.Position(Flight-Delay)+FVector(0,0,18);
            const FVector Screen = Project(P);
            const float Heat = 1-Delay/.85f;
            Sparks.Trail(Previous,Screen,S*(2+5*Heat),Gold.CopyWithNewOpacity(Heat));
            Sparks.Glow(Screen,(9+16*Heat)*S,Gold.CopyWithNewOpacity(.35f*Heat));
            Sparks.Glow(Screen,5*S,Hot.CopyWithNewOpacity(Heat));
            Sparks.Glow(Project(P+Random.VRand()*Delay*165),5*S,Gold.CopyWithNewOpacity(Heat));
            Previous = Screen;
        }
    }

    if (Burst>=0 && Burst<2.8f)
    {
        const FVector Center = Show.Position(Show.FlightTime);
        const FVector Origin = Project(Center);
        Sparks.Glow(Origin,300*S,Gold.CopyWithNewOpacity(.72f*FMath::Exp(-2.2f*Burst)));
        Sparks.Glow(Origin,135*S,Hot.CopyWithNewOpacity(FMath::Exp(-5.f*Burst)));
        Sparks.Glow(Origin,15*S,Hot.CopyWithNewOpacity(FMath::Max(0.f,1-Burst)));
        // A single spherical shell with a slower, glittering gold heart.
        // Sample its recent trajectory under drag and gravity, independent of frame rate.
        Sparks.Triangles.Reserve(13000);
        for (int32 I=0; I<340; ++I)
        {
            const bool Outer = I%3 != 0;
            const float Speed = Outer ? Random.FRandRange(1850,2130) : Random.FRandRange(760,1340);
            const FVector Velocity = Random.VRand()*Speed*.84f;
            const float Life = Random.FRandRange(1.65f,2.77f)*(Outer ? 1.f : .78f);
            const float Width = Random.FRandRange(1.25f,2.4f)*S;
            const float Fade = 1-FMath::SmoothStep(Life*.55f,Life,Burst);
            if (Fade<=0) continue;
            const auto Position = [&](float T)
            {
                return Center+Velocity*((1-FMath::Exp(-1.26f*T))/1.26f)+FVector(36,8,-106)*T*T;
            };
            const FVector Head = Project(Position(Burst));
            const FLinearColor Tip = Outer && I%2 ? Mint : Hot;
            const float Twinkle = .7f+.3f*FMath::Sin(31*Burst+I*73.f);
            Sparks.Glow(Head,Width*5,Tip.CopyWithNewOpacity(.22f*Fade));
            Sparks.Glow(Head,Width*1.9f,Tip.CopyWithNewOpacity(Twinkle*Fade));
            FVector Previous = Head;
            for (int32 J=1; J<=12; ++J)
            {
                const float U = J/12.f;
                const float T = Burst-U*FMath::Min(Burst,.96f);
                const FVector Screen = Project(Position(T));
                const FLinearColor Tint = !Outer ? Hot : U<.18f ? Tip : U<.65f && I%5 ? Scarlet : Gold;
                const float Bright = Fade*(1-.82f*U);
                Sparks.Trail(Previous,Screen,Width*(1-.48f*U),Tint.CopyWithNewOpacity(.83f*Bright));
                if (J%3==0)
                {
                    const FVector P = Position(T)+FVector(FMath::Sin(I*J),FMath::Cos(I+J),-2)*U*35;
                    Sparks.Glow(Project(P),3.8f*S,Hot.CopyWithNewOpacity(Twinkle*Bright));
                }
                Previous = Screen;
            }
        }
    }
    if (Sparks.Triangles.Num())
    {
        FCanvasTriangleItem Batch(Sparks.Triangles,Show.Spark->Resource);
        Batch.BlendMode = SE_BLEND_Additive;
        Canvas->DrawItem(Batch);
    }
}
