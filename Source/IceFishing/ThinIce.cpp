#include "ThinIce.h"
#include "LakeGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

AThinIce::AThinIce()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
    Surface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Surface"));
    SetRootComponent(Surface);
    Surface->SetMobility(EComponentMobility::Static);
    Surface->SetCollisionProfileName(TEXT("BlockAll"));
    Hairline = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Hairline"));
    Fracture = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Fracture"));
    Fracture->SetMobility(EComponentMobility::Movable);
    Water = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Water"));
    for (auto* Part : {Hairline, Fracture, Water})
    {
        Part->SetupAttachment(Surface);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(false);
        Part->SetVisibility(false);
    }
}

void AThinIce::Generate(UWorld* World, int32 Seed)
{
    TArray<AThinIce*> Candidates;
    for (TActorIterator<AThinIce> It(World); It; ++It)
        Candidates.Add(*It);
    Candidates.Sort([](const AThinIce& A, const AThinIce& B) {
        const auto X = A.GetActorLocation(), Y = B.GetActorLocation();
        return X.X == Y.X ? X.Y < Y.Y : X.X < Y.X;
    });
    FRandomStream Stream(Seed);
    const int32 Count = FMath::Min<int32>(WeakCount, Candidates.Num());
    for (int32 I=0; I<Count; ++I)
    {
        Candidates.Swap(I, Stream.RandRange(I,Candidates.Num()-1));
        auto* Site = Candidates[I];
        Site->bWeak = true;
        Site->Hairline->SetVisibility(true);
        Site->SetActorTickEnabled(true);
    }
    UE_LOG(LogTemp, Log, TEXT("Winter Lake seed %d, %d weak sites of %d"), Seed, Count, Candidates.Num());
}

void AThinIce::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* Player = Cast<ALakeWalker>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Player) return;
    const auto Offset = Player->GetActorLocation() - GetActorLocation();
    if (bBroken)
    {
        // Arrest horizontal momentum once the feet are in the water. A sprint
        // across an existing opening must not carry the pawn under solid ice.
        if (Offset.SizeSquared2D() > FMath::Square(520.f) || Offset.Z >= 65.f || Player->IsSubmerged()) return;
        auto* Movement = Player->GetCharacterMovement();
        Movement->Velocity.X = Movement->Velocity.Y = 0.f;
        if (Offset.Z < -95.f)
        {
            UGameplayStatics::PlaySoundAtLocation(this, SplashSound, GetActorLocation());
            Player->FallThroughIce();
        }
        return;
    }

    // Leave room for the character capsule inside the narrowest part of the rim.
    const bool Loaded = Player->GetMovementBase() == Surface && Player->GetCharacterMovement()->IsMovingOnGround()
        && Offset.SizeSquared2D() < FMath::Square(295.f);
    if (!Loaded)
    {
        if (Pressure > 0.f)
        {
            const auto* Lake = GetWorld()->GetAuthGameMode<ALakeGameMode>();
            Unloaded += DeltaSeconds;
            if (Lake && Lake->RescueTrial && Offset.SizeSquared2D()<FMath::Square(295.f) &&
                Unloaded<1.f && Player->GetCharacterMovement()->IsFalling()) return;
            Pressure = 0.f;
            Fracture->SetVisibility(false);
            Hairline->SetVisibility(true);
        }
        return;
    }
    Unloaded = 0.f;
    if (Pressure == 0.f)
    {
        Hairline->SetVisibility(false);
        Fracture->SetVisibility(true);
        UGameplayStatics::PlaySoundAtLocation(this, CrackSound, GetActorLocation());
    }
    constexpr float BreakTime = .85f;
    Pressure += DeltaSeconds;
    const float Spread = FMath::Lerp(.6f,1.f,FMath::Min(1.f,Pressure/BreakTime));
    Fracture->SetRelativeScale3D(FVector(Spread, Spread, 1));
    if (Pressure >= BreakTime)
    {
        Pressure = 0.f;
        bBroken = true;
        Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Surface->SetVisibility(false);
        Fracture->SetVisibility(false);
        Water->SetVisibility(true);
        Player->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    }
}
