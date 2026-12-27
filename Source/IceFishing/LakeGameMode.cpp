#include "LakeGameMode.h"
#include "LakeWeather.h"
#include "BackpackComponent.h"
#include "DrillComponent.h"
#include "FishingComponent.h"
#include "FireworkComponent.h"
#include "ThinIce.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "TackleShop.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, IceFishing, "IceFishing");

ALakeGameMode::ALakeGameMode()
{
    DefaultPawnClass = ALakeWalker::StaticClass();
    HUDClass = ADrillHUD::StaticClass();
}

void ALakeGameMode::StartPlay()
{
    Seed = static_cast<int32>(FGuid::NewGuid().A);
    FParse::Value(FCommandLine::Get(), TEXT("LakeSeed="), Seed);
#if !UE_BUILD_SHIPPING
    FinderTrial = FParse::Param(FCommandLine::Get(),TEXT("LakeFinder"));
    HabitatTrial = FParse::Param(FCommandLine::Get(),TEXT("LakeHabitats"));
    PressureTrial = FParse::Param(FCommandLine::Get(),TEXT("LakePressure"));
    RescueTrial = FParse::Param(FCommandLine::Get(),TEXT("LakeRescue"));
    if (FParse::Value(FCommandLine::Get(), TEXT("LakeFixedWeather="), FixedWeather))
        FixedWeather = FMath::Clamp(FixedWeather,0,FLakeForecast::Blizzard);
#endif
    Super::StartPlay();
    AThinIce::Generate(GetWorld(), Seed);
    Weather = GetWorld()->SpawnActor<ALakeWeather>();
}

float ALakeGameMode::WeatherIntensity() const
{
    return IsValid(Weather) ? Weather->Intensity() : 0.f;
}

ALakeWalker::ALakeWalker()
{
    Backpack = CreateDefaultSubobject<UBackpackComponent>(TEXT("Backpack"));
    Drill = CreateDefaultSubobject<UDrillComponent>(TEXT("Drill"));
    Fishing = CreateDefaultSubobject<UFishingComponent>(TEXT("Fishing"));
    Firework = CreateDefaultSubobject<UFireworkComponent>(TEXT("Firework"));
    GetCapsuleComponent()->InitCapsuleSize(34.f, 90.f);
    auto* View = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    View->SetupAttachment(GetCapsuleComponent());
    View->SetRelativeLocation(FVector(0, 0, 76.f));
    View->bUsePawnControlRotation = true;
    View->FieldOfView = 90.f;
    bUseControllerRotationYaw = true;
    GetCharacterMovement()->JumpZVelocity = 340.f;
    GetCharacterMovement()->AirControl = 0.25f;
    Walk();
}

void ALakeWalker::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("Forward", this, &ALakeWalker::Forward);
    Input->BindAxis("Right", this, &ALakeWalker::Right);
    Input->BindAxis("Turn", this, &ALakeWalker::Turn);
    Input->BindAxis("LookUp", this, &ALakeWalker::LookUp);
    Input->BindAction("Backpack", IE_Pressed, this, &ALakeWalker::ToggleBackpack);
    Input->BindAction("Firework1", IE_Pressed, Firework, &UFireworkComponent::Place);
    Input->BindAction("Drill", IE_Pressed, this, &ALakeWalker::Interact);
    Input->BindAction("Drill", IE_Released, Drill, &UDrillComponent::Cancel);
    Input->BindAction("FishingRod", IE_Pressed, Fishing, &UFishingComponent::Toggle);
    Input->BindAction("ChangeBait", IE_Pressed, Fishing, &UFishingComponent::ChangeBait);
    Input->BindAction("Fish", IE_Pressed, Fishing, &UFishingComponent::Use);
    Input->BindAction("Fish", IE_Released, Fishing, &UFishingComponent::Release);
    Input->BindAction("LiftFish", IE_Pressed, Fishing, &UFishingComponent::Lift);
    Input->BindAction("HookWidth", IE_Pressed, Fishing, &UFishingComponent::ToggleHookWidth);
    Input->BindAction("FishPreview", IE_Pressed, Fishing, &UFishingComponent::ToggleAlmanac);
    Input->BindAction("PreviousFish", IE_Pressed, Fishing, &UFishingComponent::PreviousFish);
    Input->BindAction("NextFish", IE_Pressed, Fishing, &UFishingComponent::NextFish);
    Input->BindAction("Jump", IE_Pressed, this, &ALakeWalker::TryJump);
    Input->BindAction("Jump", IE_Released, this, &ACharacter::StopJumping);
    Input->BindAction("Run", IE_Pressed, this, &ALakeWalker::Run);
    Input->BindAction("Run", IE_Released, this, &ALakeWalker::Walk);
}

void ALakeWalker::Forward(float Amount) { AddMovementInput(GetActorForwardVector(), Amount); }
void ALakeWalker::Right(float Amount) { AddMovementInput(GetActorRightVector(), Amount); }

void ALakeWalker::Turn(float Amount)
{
    if (!Fishing->CapturesMouse()) AddControllerYawInput(Amount);
}

void ALakeWalker::LookUp(float Amount)
{
    // The LookUp axis maps forward mouse travel to a negative value.
    if (Fishing->CapturesMouse()) Fishing->Pull(-Amount);
    else AddControllerPitchInput(Amount);
}

bool ALakeWalker::InShop() const { return Shop && Shop->IsInside(); }
void ALakeWalker::Run() { if (!Backpack->IsOpen() && !InShop()) GetCharacterMovement()->MaxWalkSpeed = 640.f; }
void ALakeWalker::Walk() { GetCharacterMovement()->MaxWalkSpeed = InShop() ? 200.f : 360.f; }

void ALakeWalker::Interact()
{
    if (bSubmerged || Backpack->IsOpen()) return;
    if (Firework->Light()) { StopJumping(); Walk(); }
    else if (Shop && Shop->Interact(this)) Walk();
    else Drill->Start();
}

void ALakeWalker::TryJump()
{
    Drill->Cancel();
    Fishing->Retrieve();
    if (!Backpack->IsOpen() && !InShop()) Jump();
}

void ALakeWalker::ToggleBackpack()
{
    if (bSubmerged) return;
    Drill->Cancel();
    if (Backpack->IsOpen())
    {
        Backpack->Close();
        return;
    }
    StopJumping();
    Walk();
    Backpack->Open(Cast<APlayerController>(GetController()));
}

void ALakeWalker::BeginPlay()
{
    Super::BeginPlay();
    ShoreStart = GetActorTransform();
    Shop = GetWorld()->SpawnActor<ATackleShop>(FVector(-10880,-620,-2500),FRotator::ZeroRotator);
}

void ALakeWalker::FallThroughIce()
{
    if (bSubmerged) return;
    bSubmerged = true;
    Fishing->Journal.Event(TEXT("fall"), *Backpack, GetActorLocation());
    Fishing->Stow();
    Drill->Cancel();
    Backpack->Close();
    StopJumping();
    Walk();
    GetCharacterMovement()->DisableMovement();
    auto* PC = Cast<APlayerController>(GetController());
    if (PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->StartCameraFade(.35f, 1.f, .65f, FLinearColor(.005f,.036f,.065f), false, true);
    GetWorldTimerManager().SetTimer(Recovery, this, &ALakeWalker::ReturnToShore, 1.25f, false);
}

bool ALakeWalker::FindRescue(FVector& Point) const
{
    const FVector Origin = GetActorLocation();
    const auto* Capsule = GetCapsuleComponent();
    FCollisionQueryParams Ignore(NAME_None,false,this);
    const auto Shape = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),
        Capsule->GetScaledCapsuleHalfHeight());
    // Search outwards from the fall, starting back toward the bank. Verify
    // floor, clearance and distance from every hazardous rim independently.
    for (float Radius : {650.f,850.f,1100.f})
    {
        for (int32 I=0; I<16; ++I)
        {
            const float Angle = PI+I*PI/8;
            const FVector XY(Origin.X+Radius*FMath::Cos(Angle),Origin.Y+Radius*FMath::Sin(Angle),0);
            FHitResult Hit;
            if (!GetWorld()->LineTraceSingleByChannel(Hit,XY+FVector(0,0,180),XY-FVector(0,0,20),
                ECC_Visibility,Ignore) || Hit.ImpactNormal.Z<.95f) continue;
            const auto* GroundMesh = Cast<UStaticMeshComponent>(Hit.GetComponent());
            const auto* Plate = Cast<AThinIce>(Hit.GetActor());
            if (!GroundMesh || !GroundMesh->GetStaticMesh()) continue;
            if (Plate ? Plate->Surface!=GroundMesh || Plate->IsWeak() || Plate->IsBroken() :
                GroundMesh->GetStaticMesh()->GetFName()!=TEXT("LakeIce")) continue;
            bool Unsafe = Firework->Occupies(XY);
            for (TActorIterator<AThinIce> It(GetWorld()); It; ++It)
                if (It->IsWeak() && FVector::DistSquared2D(It->GetActorLocation(),XY)<FMath::Square(590.f))
                {
                    Unsafe = true;
                    break;
                }
            if (Unsafe) continue;
            const FVector Target = Hit.ImpactPoint+FVector(0,0,Capsule->GetScaledCapsuleHalfHeight()+3.f);
            if (GetWorld()->OverlapBlockingTestByProfile(Target,FQuat::Identity,
                Capsule->GetCollisionProfileName(),Shape,Ignore)) continue;
            Point = Target;
            return true;
        }
    }
    return false;
}

void ALakeWalker::ReturnToShore()
{
    FVector Point;
    const auto* Lake = GetWorld()->GetAuthGameMode<ALakeGameMode>();
    const bool Local = Lake && Lake->RescueTrial && FindRescue(Point);
    if (Local) SetActorLocation(Point,false,nullptr,ETeleportType::TeleportPhysics);
    else SetActorTransform(ShoreStart, false, nullptr, ETeleportType::TeleportPhysics);
    Fishing->Journal.Event(TEXT("rescue"),*Backpack,GetActorLocation(),Local ? TEXT("ice") : TEXT("bank"));
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    bSubmerged = false;
    if (auto* PC = Cast<APlayerController>(GetController()))
    {
        if (!Local) PC->SetControlRotation(ShoreStart.Rotator());
        if (PC->PlayerCameraManager)
            PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, .65f, FLinearColor(.005f,.036f,.065f));
    }
}
