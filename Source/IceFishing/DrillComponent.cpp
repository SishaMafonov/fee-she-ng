#include "DrillComponent.h"
#include "BackpackComponent.h"
#include "LakeGameMode.h"
#include "TackleShop.h"
#include "FishingComponent.h"
#include "ThinIce.h"
#include "FireworkComponent.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    void SetVisual(UStaticMeshComponent* Part, UStaticMesh* Mesh)
    {
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetStaticMesh(Mesh);
    }
}

AFishingHole::AFishingHole()
{
    auto* Wall = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cut edge"));
    SetRootComponent(Wall);
    SetVisual(Wall, ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Winter/BoreWall")).Object);
    auto* Water = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Water"));
    Water->SetupAttachment(Wall);
    SetVisual(Water, ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Winter/BoreWater")).Object);
    Water->SetMaterial(0,ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/Fish/Perch/M_BoreSurface")).Object);
    auto* Depth = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Deep water"));
    Depth->SetupAttachment(Wall);
    SetVisual(Depth, Water->GetStaticMesh());
    Depth->SetRelativeLocation(FVector(0,0,-55));
    Depth->SetRelativeScale3D(FVector(5,5,1));
    auto* Chips = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Slush"));
    Chips->SetupAttachment(Wall);
    SetVisual(Chips, ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Winter/IceChips")).Object);
}

void UBoreMap::Cut(UStaticMesh* Lake, FVector Position)
{
    // See Tools/import_drill.py. 512 x 50 cm covers the entire 250 m sheet.
    constexpr int32 Side = 512;
    const bool First = Centers == nullptr;
    if (First)
    {
        Centers = UTexture2D::CreateTransient(Side, Side, PF_B8G8R8A8);
        Centers->SRGB = false;
        Centers->NeverStream = true;
        Centers->Filter = TF_Nearest;
    }
    auto& Bulk = Centers->PlatformData->Mips[0].BulkData;
    auto* Pixels = static_cast<FColor*>(Bulk.Lock(LOCK_READ_WRITE));
    if (First) FMemory::Memzero(Pixels, Side*Side*sizeof(FColor));

    // Record a centre in every cell touched by the 14 cm radius. Keep holes
    // a metre apart so no texel needs to encode two centres.
    const auto Cell = [=](float V) { return FMath::Clamp(FMath::FloorToInt(V/50.f) + Side/2,0,Side-1); };
    const auto Encode = [=](float V, int32 I) {
        const float Origin = (I-Side/2+.5f)*50;
        return uint8(FMath::RoundToInt(255*(.5f+(V-Origin)/100)));
    };
    for (int32 Y=Cell(Position.Y-15); Y<=Cell(Position.Y+15); ++Y)
        for (int32 X=Cell(Position.X-15); X<=Cell(Position.X+15); ++X)
            Pixels[Y*Side + X] = FColor(Encode(Position.X,X), Encode(Position.Y,Y),0,255);
    Bulk.Unlock();
    Centers->UpdateResource();
    if (!First) return;

    auto* Ice = UMaterialInstanceDynamic::Create(Lake->GetMaterial(0), this);
    Ice->SetTextureParameterValue(TEXT("BoreMap"), Centers);
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
    {
        auto* Surface = It->GetStaticMeshComponent();
        if (Surface->GetStaticMesh() == Lake) Surface->SetMaterial(0, Ice);
    }
    for (TActorIterator<AThinIce> It(GetWorld()); It; ++It)
        It->Surface->SetMaterial(0, Ice);
}

UDrillComponent::UDrillComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PostPhysics;
    Lake = ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Winter/LakeIce")).Object;
    ToolMesh = ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Winter/HandAuger")).Object;
    ChipMesh = ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Winter/IceChips")).Object;
    CuttingSound = ConstructorHelpers::FObjectFinder<USoundWave>(TEXT("/Game/Winter/AugerCut")).Object;
}

void UDrillComponent::BeginPlay()
{
    Super::BeginPlay();
    Walker = CastChecked<ALakeWalker>(GetOwner());
    auto Visual = [&](UStaticMesh* Mesh) {
        auto* Part = NewObject<UStaticMeshComponent>(Walker);
        SetVisual(Part, Mesh);
        Part->SetVisibility(false);
        Part->RegisterComponent();
        return Part;
    };
    Auger = Visual(ToolMesh);
    Shavings = Visual(ChipMesh);
    Audio = NewObject<UAudioComponent>(Walker);
    Audio->bAutoActivate = false;
    Audio->SetSound(CuttingSound);
    Audio->RegisterComponent();
}

void UDrillComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    Cancel();
    Super::EndPlay(Reason);
}

bool UDrillComponent::IsIce(const UPrimitiveComponent* Floor) const
{
    if (!Floor) return false;
    if (auto* Site = Cast<AThinIce>(Floor->GetOwner()))
        return Floor == Site->Surface && !Site->IsBroken();
    const auto* Mesh = Cast<UStaticMeshComponent>(Floor);
    return Mesh && Mesh->GetStaticMesh() == Lake;
}

AFishingHole* UDrillComponent::AimedHole() const
{
    AFishingHole* Hole = nullptr;
    FVector Aim;
    Inspect(Aim, &Hole);
    return Hole;
}

UDrillComponent::ESpot UDrillComponent::Inspect(FVector& Point, AFishingHole** OutHole) const
{
    if (!Walker->IsLocallyControlled() || Walker->IsSubmerged() || Walker->Backpack->IsOpen() ||
        !Walker->GetCharacterMovement()->IsMovingOnGround() || !IsIce(Walker->GetMovementBase()))
        return ESpot::NoIce;
    FVector Eye;
    FRotator View;
    // Use the actual first-person camera height, including the character's eye offset.
    Walker->GetController()->GetPlayerViewPoint(Eye, View);
    if (View.Vector().Z > -.68f) return ESpot::AimLower;
    FCollisionQueryParams Params(NAME_None,false,Walker);
    FHitResult Hit;
    if (!GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+View.Vector()*240.f,ECC_Visibility,Params)
        || !IsIce(Hit.GetComponent())) return ESpot::NoIce;
    Point = Hit.ImpactPoint;
    Point.Z = 0;
    if (Walker->Firework->Occupies(Point)) return ESpot::NoIce;
    bool NearHole = false;
    bool NearDepleted = false;
    for (TActorIterator<AFishingHole> It(GetWorld()); It; ++It)
    {
        const float DistSq = FVector::DistSquared2D(It->GetActorLocation(), Point);
        if (DistSq <= FMath::Square(14.f))
        {
            if (OutHole) *OutHole = *It;
            return It->IsDepleted() ? ESpot::Depleted : ESpot::Hole;
        }
        NearDepleted |= It->IsDepleted() && DistSq < FMath::Square(AFishingHole::RestMetres*100.f);
        NearHole |= DistSq < FMath::Square(105.f);
    }
    if (NearHole && !NearDepleted) return ESpot::TooClose;
    if (Walker->Backpack->DrillLevel < 1) return ESpot::NoDrill;
    if (FVector::DistSquared2D(Walker->GetActorLocation(), Point)<FMath::Square(52.f))
        return ESpot::AimLower;
    for (TActorIterator<AThinIce> It(GetWorld()); It; ++It)
    {
        if (!It->IsWeak()) continue;
        if (FVector::DistSquared2D(It->GetActorLocation(),Point)<FMath::Square(480.f) ||
            Walker->GetMovementBase()==It->Surface) return ESpot::Weak;
    }
    if (NearDepleted) return ESpot::Depleted;
    if (GetWorld()->LineTraceTestByChannel(Point-FVector(0,0,2),Point-FVector(0,0,55),ECC_Visibility,Params))
        return ESpot::Shallow;
    if (Walker->GetVelocity().SizeSquared2D()>FMath::Square(5.f)) return ESpot::Moving;
    return ESpot::Ready;
}

void UDrillComponent::Message(const TCHAR* Text)
{
    Feedback = Text;
    MessageUntil = GetWorld()->TimeSeconds + 1.5f;
}

void UDrillComponent::Start()
{
    if (bCutting || Walker->Backpack->IsOpen() || Walker->IsSubmerged()) return;
    Hover = Inspect(Target);
    switch (Hover)
    {
        case ESpot::Ready: break;
        case ESpot::NoIce: Message(TEXT("Stand on solid lake ice")); return;
        case ESpot::NoDrill: Message(TEXT("Ice drill required")); return;
        case ESpot::AimLower: Message(TEXT("Aim down at the ice in front of you")); return;
        case ESpot::Weak: Message(TEXT("Weak ice  /  Move to solid ice")); return;
        case ESpot::Hole: Message(TEXT("Fishing hole")); return;
        case ESpot::Depleted: Message(*AFishingHole::MoveHint()); return;
        case ESpot::TooClose: Message(TEXT("Too close to a fishing hole")); return;
        case ESpot::Shallow: Message(TEXT("Too shallow  /  Move farther out")); return;
        case ESpot::Moving: Message(TEXT("Stand still to drill")); return;
    }
    MessageUntil = 0.f;
    Walker->Fishing->Stow();
    Stance = Walker->GetActorLocation();
    InitialYaw = Walker->GetActorRotation().Yaw;
    bCutting = true;
    Auger->SetWorldLocationAndRotation(Target, FRotator(0,InitialYaw,0));
    Auger->SetVisibility(true);
    Shavings->SetWorldLocation(Target);
    Shavings->SetWorldScale3D(FVector(.15f));
    Shavings->SetVisibility(true);
    Audio->SetWorldLocation(Target);
    Audio->Play();
}

void UDrillComponent::Cancel()
{
    if (!bCutting) return;
    bCutting = false;
    Elapsed = 0.f;
    Auger->SetVisibility(false);
    Shavings->SetVisibility(false);
    Audio->Stop();
}

void UDrillComponent::Finish()
{
    auto* Hole = GetWorld()->SpawnActor<AFishingHole>(Target,FRotator::ZeroRotator);
    if (Hole)
    {
        GetWorld()->GetSubsystem<UBoreMap>()->Cut(Lake,Target);
        Message(TEXT("Fishing hole ready"));
    }
    Cancel();
}

void UDrillComponent::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta,Type,Tick);
    FVector Aim;
    Hover = Inspect(Aim);
    if (!bCutting) return;
    if (Hover != ESpot::Ready || FVector::DistSquared2D(Stance,Walker->GetActorLocation())>9.f ||
        FVector::DistSquared2D(Aim,Target)>FMath::Square(28.f))
    {
        Cancel();
        return;
    }
    Elapsed += Delta;
    const float T = FMath::Min(Progress(),1.f);
    const float Angle = 360.f*(1.55f*Elapsed-.08f*FMath::Sin(2.f*PI*Elapsed));
    Auger->SetWorldLocationAndRotation(Target-FVector(0,0,22*T), FRotator(0,InitialYaw+Angle,0));
    Shavings->SetWorldScale3D(FVector(.15f+.85f*T));
    if (T>=1) Finish();
}

FString UDrillComponent::Prompt() const
{
    if (!Walker || Walker->Backpack->IsOpen() || Walker->IsSubmerged()) return FString();
    if (bCutting) return TEXT("Drilling...");
    if (MessageUntil > GetWorld()->TimeSeconds) return Feedback;
    switch (Hover)
    {
        case ESpot::Ready: return TEXT("Hold  E  to drill");
        case ESpot::Weak: return TEXT("Weak ice");
        case ESpot::Hole: return TEXT("F   Equip fishing rod");
        case ESpot::Depleted: return AFishingHole::MoveHint();
        case ESpot::TooClose: return TEXT("Too close to a fishing hole");
        case ESpot::Shallow: return TEXT("Shallow water");
        default: return FString();
    }
}

void ADrillHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Walker = Cast<ALakeWalker>(GetOwningPawn());
    if (!Walker || !Canvas) return;
    const auto* Drill = Walker->Drill;
    const bool Rod = Walker->Fishing->IsEquipped() || Walker->Fishing->IsPreviewing();
    if (Walker->Backpack->IsOpen()) return;
    if (Walker->Firework->IsPlaying())
    {
        DrawFirework(*Walker->Firework);
        return;
    }
    const auto* Lake = GetWorld()->GetAuthGameMode<ALakeGameMode>();
    if (Lake && Lake->HabitatTrial && !Walker->InShop() && !Walker->Fishing->HasLineOut() &&
        !Walker->Fishing->IsPreviewing() && !Walker->IsSubmerged())
    {
        const auto Point = Walker->GetActorLocation();
        const auto Area = LakeFish::AreaAt(Point.X);
        const float Unit = FMath::Min(Canvas->SizeY/800.f,Canvas->SizeX/1050.f);
        DrawRect(FLinearColor(.008f,.026f,.042f,.9f),Canvas->SizeX-262*Unit,24*Unit,238*Unit,61*Unit);
        DrawText(LakeFish::AreaLabel(Area),FLinearColor::White,Canvas->SizeX-248*Unit,31*Unit,
            GEngine->GetLargeFont(),1.45f*Unit);
        const float East = Walker->GetControlRotation().Vector().GetSafeNormal2D().X;
        const TCHAR* Bearing = East>.5f ? TEXT("East   /   Ridge ahead") : East<-.5f ?
            TEXT("West   /   Pine & Fin ahead") : TEXT("Turn toward the ridge");
        DrawText(Bearing,FLinearColor(.22f,.83f,.65f),Canvas->SizeX-248*Unit,58*Unit,
            GEngine->GetLargeFont(),1.14f*Unit);
    }
    if (Walker->Fishing->AttemptInProgress())
    {
        if (const auto* Fight = Walker->Fishing->Encounter()) DrawFight(*Fight);
        return;
    }
    FString Text = Walker->Firework->Prompt();
    if (Text.IsEmpty() && !Walker->Fishing->HasLineOut() && Walker->Shop) Text = Walker->Shop->Prompt(Walker);
    if (Walker->Fishing->IsEquipped())
    {
        const FString Result = Walker->Fishing->Prompt();
        if (Text.IsEmpty() && !Result.IsEmpty()) DrawFishingResult(Result, Walker->Fishing->PromptIcon());
        if (Walker->Fishing->HasLineOut()) return;
        const auto& Box = Walker->Backpack->Storage;
        const auto& Bait = LakeBait::Get(Box.EquippedBait());
        const float S = FMath::Min(Canvas->SizeY/800.f,Canvas->SizeX/1050.f);
        const FLinearColor Ink(.008f,.026f,.042f,.94f), Mint(.22f,.83f,.65f);
        DrawRect(Ink,24*S,24*S,246*S,105*S);
        DrawTexture(Walker->Backpack->Art(Bait.Icon),32*S,30*S,54*S,63*S,0,0,1,1);
        DrawText(FString::Printf(TEXT("%s   x%d"),Bait.Label,Box.BaitCount()),FLinearColor::White,
            94*S,34*S,GEngine->GetLargeFont(),1.7f*S);
        DrawText(Box.HasOtherBait() ? TEXT("Q   Switch bait") : TEXT("P   Fish almanac"),Mint,
            94*S,65*S,GEngine->GetLargeFont(),1.35f*S);
        const auto* Target = Drill->AimedHole();
        if (Lake && Lake->FinderTrial && Box.HasFinder() && Target && !Target->IsDepleted())
        {
            const int32 Loss = Lake->PressureTrial ?
                Lake->Pressure.Penalty(Target->GetActorLocation(),GetWorld()->TimeSeconds) : 0;
            const int32 Chance = FFishingFight::FishChance(Lake->WeatherIntensity())-Loss;
            DrawRect(Ink,24*S,194*S,340*S,38*S);
            DrawText(FString::Printf(TEXT("Finder    /    %d%% bite per check"),Chance),Mint,
                34*S,201*S,GEngine->GetLargeFont(),1.42f*S);
        }
        if (Lake && Lake->PressureTrial && Target)
        {
            const int32 Penalty = Lake->Pressure.Penalty(Target->GetActorLocation(),GetWorld()->TimeSeconds);
            if (Penalty)
            {
                DrawRect(Ink,24*S,132*S,340*S,58*S);
                DrawText(FString::Printf(TEXT("Low activity   /   -%d points"),Penalty),FLinearColor(1,.65f,.2f),
                    34*S,137*S,GEngine->GetLargeFont(),1.42f*S);
                DrawText(TEXT("Try another patch or let this one rest"),FLinearColor::White,
                    34*S,164*S,GEngine->GetLargeFont(),1.16f*S);
            }
        }
        DrawText(Walker->Fishing->WideHook ? TEXT("H   Hook   240 ms") : TEXT("H   Hook   120 ms"),Mint,
            94*S,91*S,GEngine->GetLargeFont(),1.35f*S);
    }
    else if (Text.IsEmpty()) Text = Rod ? Walker->Fishing->Prompt() : Drill->Prompt();
    if (Text.IsEmpty() && !Rod) return;
    const float CX = Canvas->SizeX*.5f, CY = Canvas->SizeY*.5f;
    const float Scale = FMath::Clamp(Canvas->SizeY/900.f,.8f,1.6f);
    const FLinearColor Ink(.008f,.025f,.039f,.9f), Gold(1.f,.43f,.078f,1.f);
    auto* Font = GEngine->GetLargeFont();
    float W,H;
    const float TextScale = Scale * 1.4f;
    GetTextSize(Text,W,H,Font,TextScale);
    const float Y = Canvas->SizeY*(Rod || Walker->InShop() ? .9f : .76f);
    const float Half = FMath::Max(94*Scale,W*.5f+22*Scale);
    if (!Text.IsEmpty())
    {
        DrawRect(Ink,CX-Half,Y-H*.5f-12*Scale,2*Half,H+24*Scale);
        DrawText(Text,FLinearColor::White,CX-W*.5f,Y-H*.5f,Font,TextScale);
    }
    if (Drill->IsDrilling())
        DrawRect(Gold,CX-Half,Y+H*.5f+8*Scale,2*Half*Drill->Progress(),4*Scale);
    else if (!Walker->InShop() && !Walker->Fishing->HasLineOut() && !Walker->Fishing->IsPreviewing())
    {
        DrawRect(Ink,CX-4*Scale,CY-4*Scale,8*Scale,8*Scale);
        DrawRect(Gold,CX-2*Scale,CY-2*Scale,4*Scale,4*Scale);
    }
}
