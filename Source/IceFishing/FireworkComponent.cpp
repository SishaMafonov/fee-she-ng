#include "FireworkComponent.h"
#include "LakeGameMode.h"
#include "BackpackComponent.h"
#include "DrillComponent.h"
#include "FishingComponent.h"
#include "ThinIce.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"

UFireworkComponent::UFireworkComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    Model = ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Winter/Starburst")).Object;
    Spark = ConstructorHelpers::FObjectFinder<UTexture2D>(TEXT("/Game/Backpack/Spark")).Object;
    Fizz = ConstructorHelpers::FObjectFinder<USoundWave>(TEXT("/Game/Winter/StarFizz")).Object;
    Rise = ConstructorHelpers::FObjectFinder<USoundWave>(TEXT("/Game/Winter/StarRise")).Object;
    Bloom = ConstructorHelpers::FObjectFinder<USoundWave>(TEXT("/Game/Winter/StarBloom")).Object;
}

bool UFireworkComponent::Ready() const
{
    auto* Player = CastChecked<ALakeWalker>(GetOwner());
    if (!Player->IsLocallyControlled() || Player->InShop() || Player->IsSubmerged() ||
        Player->Backpack->IsOpen() || Player->Drill->IsDrilling() ||
        Player->Fishing->HasLineOut() || Player->Fishing->IsPreviewing() ||
        !Player->GetCharacterMovement()->IsMovingOnGround()) return false;
    const auto* Floor = Player->GetMovementBase();
    const auto* Ice = Floor ? Cast<AThinIce>(Floor->GetOwner()) : nullptr;
    return !Ice || !Ice->IsWeak();
}

bool UFireworkComponent::FindSpot(FVector& Point) const
{
    const auto* Player = CastChecked<ALakeWalker>(GetOwner());
    const FVector Ahead = FRotator(0,Player->GetControlRotation().Yaw,0).Vector();
    const FVector Aim = Player->GetActorLocation() + Ahead*235;
    FCollisionQueryParams Params(NAME_None,false,Player);
    FHitResult Hit;
    if (!GetWorld()->LineTraceSingleByChannel(Hit,Aim+FVector(0,0,60),Aim-FVector(0,0,250),ECC_Visibility,Params)
        || Hit.ImpactNormal.Z < .9f) return false;
    const auto* Mesh = Cast<UStaticMeshComponent>(Hit.GetComponent());
    if (const auto* Ice = Cast<AThinIce>(Hit.GetActor()))
    {
        if (Mesh != Ice->Surface || Ice->IsWeak() || Ice->IsBroken()) return false;
    }
    else
    {
        if (!Mesh || !Mesh->GetStaticMesh()) return false;
        const FName Ground = Mesh->GetStaticMesh()->GetFName();
        if (Ground != TEXT("Snowbank") && Ground != TEXT("LakeIce")) return false;
    }
    Point = Hit.ImpactPoint;
    for (TActorIterator<AFishingHole> It(GetWorld()); It; ++It)
        if (FVector::DistSquared2D(It->GetActorLocation(),Point) < FMath::Square(45.f)) return false;
    const FVector Top = Point + FVector(0,0,35);
    return !GetWorld()->LineTraceTestByChannel(Player->GetPawnViewLocation(),Top,ECC_Visibility,Params) &&
           !GetWorld()->LineTraceTestByChannel(Top,Top+FVector(0,0,3000),ECC_Visibility,Params);
}

void UFireworkComponent::Place()
{
    auto* Player = CastChecked<ALakeWalker>(GetOwner());
    if (Phase != EPhase::Idle || !Player->Backpack->Storage.HasFirework() || !Model || !Ready()) return;
    if (!FindSpot(Base))
    {
        HintUntil = GetWorld()->TimeSeconds+2.5f;
        return;
    }
    Player->Fishing->Stow();
    Player->Backpack->Storage.UseFirework();
    Player->Fishing->SaveCareer();
    Rocket = NewObject<UStaticMeshComponent>(Player);
    Rocket->SetStaticMesh(Model);
    Rocket->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Rocket->SetWorldLocationAndRotation(Base,FRotator(0,Player->GetControlRotation().Yaw,0));
    Rocket->RegisterComponent();
    Phase = EPhase::Placed;
    HintUntil = 0;
    Player->GetController()->SetControlRotation((Base+FVector(0,0,39)-Player->GetPawnViewLocation()).Rotation());
}

bool UFireworkComponent::Occupies(FVector Point) const
{
    return Phase == EPhase::Placed && FVector::DistSquared2D(Base,Point)<FMath::Square(45.f);
}

bool UFireworkComponent::CanLight() const
{
    if (Phase != EPhase::Placed || !Ready()) return false;
    const auto* Player = CastChecked<ALakeWalker>(GetOwner());
    const FVector ToRocket = Base-Player->GetActorLocation();
    const FVector Forward = FRotator(0,Player->GetControlRotation().Yaw,0).Vector();
    return ToRocket.SizeSquared2D() <= FMath::Square(350.f) &&
        FVector::DotProduct(ToRocket.GetSafeNormal2D(),Forward) > .72f &&
        !GetWorld()->LineTraceTestByChannel(Player->GetPawnViewLocation(),Base+FVector(0,0,40),
            ECC_Visibility,FCollisionQueryParams(NAME_None,false,Player));
}

FString UFireworkComponent::Prompt() const
{
    if (CanLight()) return TEXT("E   Light the rocket!");
    if (GetWorld()->TimeSeconds < HintUntil && Ready()) return TEXT("Find open snow or solid ice!");
    return FString();
}

bool UFireworkComponent::Light()
{
    if (!CanLight()) return false;
    auto* Player = CastChecked<ALakeWalker>(GetOwner());
    auto* PC = CastChecked<APlayerController>(Player->GetController());
    Player->Fishing->Stow();
    Player->GetCharacterMovement()->StopMovementImmediately();
    Player->ConsumeMovementInputVector();
    OriginalView = PC->GetControlRotation();
    Direction = (Base-Player->GetActorLocation()).GetSafeNormal2D();
    Player->DisableInput(PC);
    LitAt = GetWorld()->TimeSeconds;
    Phase = EPhase::Fuse;
    UGameplayStatics::PlaySoundAtLocation(this,Fizz,Base);
    SetComponentTickEnabled(true);
    return true;
}

FVector UFireworkComponent::Position(float FlightSeconds) const
{
    const float U = FMath::Clamp(FlightSeconds/FlightTime,0.f,1.f);
    const float Lift = U*U*(2.f-U);
    return Base + FVector(0,0,3000*Lift) + Direction*(1100*Lift*Lift);
}

void UFireworkComponent::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta,Type,Tick);
    auto* Player = CastChecked<ALakeWalker>(GetOwner());
    auto* PC = Cast<APlayerController>(Player->GetController());
    if (!PC) return;
    const float Age = GetWorld()->TimeSeconds-LitAt;
    const float Flight = Age-FuseTime;
    const float Burst = Flight-FlightTime;
    if (Phase == EPhase::Fuse && Flight >= 0)
    {
        Phase = EPhase::Flight;
        UGameplayStatics::PlaySoundAtLocation(this,Rise,Base);
    }
    if (Phase == EPhase::Flight)
    {
        const FVector Axis = Position(Flight+.01f)-Position(Flight-.01f);
        Rocket->SetWorldLocationAndRotation(Position(Flight),FRotationMatrix::MakeFromZY(Axis,
            FVector::CrossProduct(FVector::UpVector,Direction)).Rotator());
        if (Burst >= 0)
        {
            Phase = EPhase::Burst;
            Rocket->DestroyComponent();
            Rocket = nullptr;
            UGameplayStatics::PlaySoundAtLocation(this,Bloom,Position(FlightTime));
        }
    }

    // Follow the climb, then ease back to the exact view from ignition.
    const FVector Target = Position(Flight)+FVector(0,0,39);
    const FRotator Aim = (Target-Player->GetPawnViewLocation()).Rotation();
    const float Follow = FMath::SmoothStep(0.f,.55f,Age)*(1-FMath::SmoothStep(BloomTime-.95f,BloomTime,Burst));
    PC->SetControlRotation(OriginalView+(Aim-OriginalView).GetNormalized()*Follow);
    if (Burst >= BloomTime)
    {
        PC->SetControlRotation(OriginalView);
        Player->EnableInput(PC);
        Phase = EPhase::Idle;
        SetComponentTickEnabled(false);
    }
}
