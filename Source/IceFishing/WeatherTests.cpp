#include "LakeWeather.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "LakeGameMode.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/AutomationTest.h"
#include "UnrealClient.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FForecastTest, "IceFishing.Weather.Forecast",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FForecastTest::RunTest(const FString& Parameters)
{
    TSet<float> Starts;
    FLakeForecast Weather;
    for (int32 Seed = 0; Seed < 128; ++Seed)
    {
        Weather.Start(Seed);
        Starts.Add(Weather.Advance(0));
    }
    TestEqual(TEXT("All starting conditions occur"), Starts.Num(), 5);
    for (int32 Level = 0; Level <= 4; ++Level)
    {
        Weather.Start(33, Level);
        float Previous = Level * .25f;
        TestEqual(TEXT("Holds until five minutes"), Weather.Advance(299), Previous);
        for (int32 Step = 0; Step < 20; ++Step)
        {
            TestEqual(TEXT("No jump at check"), Weather.Advance(1), Previous);
            const float Half = Weather.Advance(45);
            const float Next = Weather.Advance(45);
            TestEqual(TEXT("Smooth midpoint"), Half, (Previous + Next) * .5f);
            TestEqual(TEXT("Just one level"), FMath::Abs(Next - Previous), .25f);
            TestTrue(TEXT("Within range"), Next >= 0 && Next <= 1);
            TestEqual(TEXT("Next check stays on schedule"), Weather.Advance(209), Next);
            Previous = Next;
        }
    }
    FLakeForecast Delayed;
    Weather.Start(57);
    Delayed.Start(57);
    for (int32 Second = 0; Second < 1845; ++Second) Weather.Advance(1);
    TestEqual(TEXT("Long frame carries over time and rolls"), Delayed.Advance(1845), Weather.Advance(0));
    return true;
}

class FWeatherViews final : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    TWeakObjectPtr<ALakeWeather> Actor;
    FLakeForecast Original;
    float Next = 0;
    int32 Level = -1;
    float Density = 0;
    float Sunlight = MAX_flt;
    bool Capturing = false;
public:
    FWeatherViews(FAutomationTestBase& InTest, ALakeWeather* Weather)
        : Test(InTest), Actor(Weather), Original(Weather->Forecast) {}

    virtual bool Update() override
    {
        ALakeWeather* Weather = Actor.Get();
        if (!Weather || !Weather->Fog || !Weather->Sun || !Weather->Sky || !Weather->Flakes ||
            !Weather->Snow->GetStaticMesh())
        {
            Test.AddError(TEXT("Missing Winter Lake weather actor, light, fog or materials"));
            return true;
        }
        float Now = Weather->GetWorld()->GetTimeSeconds();
        if (Now < Next) return false;
        if (Level >= 0 && !Capturing)
        {
            const auto* Lake = Weather->GetWorld()->GetAuthGameMode<ALakeGameMode>();
            if (Test.TestNotNull(TEXT("Lake game mode"), Lake))
                Test.TestEqual(TEXT("Fishing sees the current weather"), Lake->WeatherIntensity(), Level * .25f);
            Test.TestTrue(TEXT("Denser fog"), Weather->Fog->FogDensity > Density);
            Test.TestTrue(TEXT("Weaker sunlight"), Weather->Sun->Intensity < Sunlight);
            Test.TestEqual(TEXT("Snow outside in unsettled weather"), Weather->Snow->IsVisible(), Level > 0);
            Density = Weather->Fog->FogDensity;
            Sunlight = Weather->Sun->Intensity;
            if (FParse::Param(FCommandLine::Get(), TEXT("LakePhotos")))
            {
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Weather%d.png"), Level), false, false);
                // The viewport processes the request on the next frame.
                Capturing = true;
                return false;
            }
        }
        if (Capturing && FScreenshotRequest::IsScreenshotRequested()) return false;
        Capturing = false;
        if (++Level > 4)
        {
            Test.TestTrue(TEXT("Blizzard hides distant terrain but preserves the hole"),
                Density > 6 && Weather->Fog->StartDistance >= 200 && Weather->Fog->StartDistance < 300);
            Weather->Forecast = Original;
            return true;
        }
        Weather->Forecast.Start(1, Level);
        Next = Now + 1.f;
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeatherTest, "IceFishing.Weather.Lake",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FWeatherTest::RunTest(const FString& Parameters)
{
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        if (Context.WorldType != EWorldType::Game) continue;
        TActorIterator<ALakeWeather> Weather(Context.World());
        if (!Weather) break;
        ADD_LATENT_AUTOMATION_COMMAND(FWeatherViews(*this, *Weather));
        return true;
    }
    AddError(TEXT("Run in WinterLake with -game and snowfall assets"));
    return false;
}
#endif
