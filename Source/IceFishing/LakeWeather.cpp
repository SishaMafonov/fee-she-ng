#include "LakeWeather.h"
#include "LakeGameMode.h"
#include "FishingComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MaterialShared.h"
#include "UObject/ConstructorHelpers.h"

void FLakeForecast::Start(int32 Seed, int32 InitialLevel)
{
    Random.Initialize(Seed);
    Elapsed = 0;
    From = Target = InitialLevel >= 0 && InitialLevel <= Blizzard
        ? InitialLevel : Random.RandRange(0, Blizzard);
}

float FLakeForecast::Advance(float Seconds)
{
    Elapsed += Seconds;
    while (Elapsed >= Interval)
    {
        Elapsed -= Interval;
        From = Target;
        const bool Worsen = From == 0 || (From < Blizzard && Random.FRand() < .5f);
        Target += Worsen ? 1 : -1;
    }
    const float Blend = FMath::SmoothStep(0.f, Transition, float(Elapsed));
    return FMath::Lerp(float(From), float(Target), Blend) / Blizzard;
}

ALakeWeather::ALakeWeather()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostUpdateWork;
    Snow = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Snow"));
    SetRootComponent(Snow);
    Snow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Snow->SetCanEverAffectNavigation(false);
    Snow->SetCastShadow(false);
    Snow->SetVisibility(false);
    // The vertex shader wraps the field around the camera anywhere on the lake.
    Snow->SetBoundsScale(32.f);
    ConstructorHelpers::FObjectFinder<UStaticMesh> Field(TEXT("/Game/Winter/Flurries"));
    Snow->SetStaticMesh(Field.Object);
    ConstructorHelpers::FObjectFinder<UMaterialInterface> Ceiling(TEXT("/Game/Winter/M_WeatherSky"));
    SkyMaterial = Ceiling.Object;
}

void ALakeWeather::BeginPlay()
{
    Super::BeginPlay();
    int32 Level = INDEX_NONE;
    FParse::Value(FCommandLine::Get(), TEXT("WeatherLevel="), Level);
    const auto* Lake = GetWorld()->GetAuthGameMode<ALakeGameMode>();
    if (Lake && Lake->FixedWeather!=INDEX_NONE)
    {
        Level = Lake->FixedWeather;
        Fixed = true;
    }
    Forecast.Start(Lake ? Lake->Seed ^ 0x5A361F : static_cast<int32>(FGuid::NewGuid().A), Level);

#if WITH_EDITOR
    // On the first uncooked launch the skylight can capture a black dome
    // while the shaders are still compiling. Wait only for our two materials.
    for (auto* Material : {SkyMaterial, Snow->GetMaterial(0)})
    {
        if (Material)
            if (auto* Resource = Material->GetMaterialResource(GetWorld()->FeatureLevel))
                Resource->FinishCompilation();
    }
#endif

    TActorIterator<AExponentialHeightFog> Mist(GetWorld());
    if (Mist) Fog = Mist->GetComponent();
    TActorIterator<ADirectionalLight> Light(GetWorld());
    if (Light) Sun = Light->GetLightComponent();
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
    {
        auto* Dome = It->GetStaticMeshComponent();
        if (GetNameSafe(Dome->GetStaticMesh()) != TEXT("Dome")) continue;
        Sky = Dome->CreateDynamicMaterialInstance(0, SkyMaterial);
        break;
    }
    Flakes = Snow->CreateDynamicMaterialInstance(0);
    UpdateWeather(0);
}

void ALakeWeather::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UpdateWeather(DeltaSeconds);
}

void ALakeWeather::UpdateWeather(float DeltaSeconds)
{
    const float Intensity = Forecast.Advance(Fixed ? 0.f : DeltaSeconds);
    auto* PC = GetWorld()->GetFirstPlayerController();
    auto* Player = PC ? Cast<ALakeWalker>(PC->GetPawn()) : nullptr;
    const float Storm = Player && Player->InShop() ? 0.f : Intensity;
    if (Storm != LastStorm)
    {
        LastStorm = Storm;
        if (Sky) Sky->SetScalarParameterValue(TEXT("Storm"), Storm);
        if (Flakes) Flakes->SetScalarParameterValue(TEXT("Storm"), Storm);
        if (Sun) Sun->SetIntensity(3.65f * FMath::Square(1.f - Storm));
        if (Fog)
        {
            // Exponential steps shorten the view from the far mountains to
            // roughly 12 m. Keep the rod, float and nearby ice clear.
            Fog->SetFogDensity(.013f * FMath::Exp2(9.f * Storm));
            Fog->SetStartDistance(240.f + 1860.f * FMath::Square(1.f - Storm));
            Fog->SetFogHeightFalloff(FMath::Lerp(.12f, .01f, Storm));
            Fog->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.34f,.48f,.68f),
                FLinearColor(.53f,.64f,.76f), Storm));
        }
    }

    const bool Falling = Storm > 0 && Player && !Player->IsSubmerged() && !Player->Fishing->IsPreviewing();
    if (Snow->IsVisible() != Falling) Snow->SetVisibility(Falling);
    if (!Falling || !Flakes) return;
    const float Time = GetWorld()->GetTimeSeconds();
    const float Gust = 1.f + .22f * FMath::Sin(Time * 1.7f) + .13f * FMath::Sin(Time * .53f);
    const float Speed = 920.f * FMath::Square(Storm) * Gust;
    Drift += FVector2D(.32f, 1.f) * (Speed * DeltaSeconds);
    // Wrap on whole 18 m tiles to avoid losing precision during long sessions.
    Drift.X = FMath::Fmod(Drift.X, 1800.f);
    Drift.Y = FMath::Fmod(Drift.Y, 1800.f);
    Flakes->SetVectorParameterValue(TEXT("Wind"), FLinearColor(Drift.X, Drift.Y, Speed));
}
