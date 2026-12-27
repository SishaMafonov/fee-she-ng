#include "LakeGameMode.h"
#include "LakeWeather.h"
#include "BackpackComponent.h"
#include "DrillComponent.h"
#include "FishingComponent.h"
#include "FireworkComponent.h"
#include "ThinIce.h"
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
    Super::StartPlay();
    int32 Seed = static_cast<int32>(FGuid::NewGuid().A);
    FParse::Value(FCommandLine::Get(), TEXT("LakeSeed="), Seed);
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

void ALakeWalker::ReturnToShore()
{
    SetActorTransform(ShoreStart, false, nullptr, ETeleportType::TeleportPhysics);
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    bSubmerged = false;
    if (auto* PC = Cast<APlayerController>(GetController()))
    {
        PC->SetControlRotation(ShoreStart.Rotator());
        if (PC->PlayerCameraManager)
            PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, .65f, FLinearColor(.005f,.036f,.065f));
    }
}
