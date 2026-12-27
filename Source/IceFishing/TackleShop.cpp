#include "TackleShop.h"
#include "LakeGameMode.h"
#include "BackpackComponent.h"
#include "FishingComponent.h"
#include "DrillComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

ATackleShop::ATackleShop()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    auto Model = [&](const TCHAR* Name,FVector Offset) {
        auto* Part = CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));
        ConstructorHelpers::FObjectFinder<UStaticMesh> Asset(*(FString(TEXT("/Game/Winter/"))+Name));
        Part->SetStaticMesh(Asset.Object);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(false);
        if (RootComponent) Part->SetupAttachment(RootComponent);
        Part->SetRelativeLocation(Offset);
        return Part;
    };
    Room = Model(TEXT("TackleShop"),FVector::ZeroVector);
    SetRootComponent(Room);
    Model(TEXT("ShopLights"),FVector::ZeroVector);
    Model(TEXT("ShopKeeper"),FVector::ZeroVector);
    Head = Model(TEXT("ShopPortrait"),FVector(184,0,145));
    ConstructorHelpers::FObjectFinder<UStaticMesh> Board(TEXT("/Game/Winter/ShopSign"));
    Sign = Board.Object;
    auto* Trophy = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MountedPerch"));
    Trophy->SetupAttachment(Room);
    ConstructorHelpers::FObjectFinder<USkeletalMesh> Perch(TEXT("/Game/Fish/Perch/SK_Perch"));
    Trophy->SetSkeletalMesh(Perch.Object);
    Trophy->SetRelativeLocationAndRotation(FVector(270,-79,241),FRotator(0,90,0));
    Trophy->SetRelativeScale3D(FVector(5.3f));
    Trophy->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Trophy->SetCastShadow(false);

    auto Block = [&](const TCHAR* Name,FVector Center,FVector Half) {
        auto* Box = CreateDefaultSubobject<UBoxComponent>(FName(Name));
        Box->SetupAttachment(Room);
        Box->InitBoxExtent(Half);
        Box->SetRelativeLocation(Center);
        Box->SetCollisionProfileName(TEXT("BlockAll"));
    };
    Block(TEXT("Floor"),{0,0,-10},{310,330,11});
    Block(TEXT("Counter"),{177,0,155},{91,325,160});
    Block(TEXT("DoorWall"),{-266,0,155},{22,325,160});
    Block(TEXT("FlyWall"),{0,276,155},{297,43,160});
    Block(TEXT("RodWall"),{0,-288,155},{295,32,160});
    auto Lamp = [&](const TCHAR* Name,FVector Position,FColor Color,float Power,float Radius) {
        auto* Light = CreateDefaultSubobject<UPointLightComponent>(FName(Name));
        Light->SetupAttachment(Room);
        Light->SetRelativeLocation(Position);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetCastShadows(false);
        Light->bUseInverseSquaredFalloff = false;
        Light->LightFalloffExponent = 2.f;
        Light->SetAttenuationRadius(Radius);
        Light->SetLightColor(Color);
        Light->SetIntensity(Power);
    };
    Lamp(TEXT("CounterLamp"),{68,-30,218},FColor(255,218,170),2.7f,396);
    Lamp(TEXT("RackLamp"),{-64,179,219},FColor(255,198,138),2.3f,290);
    Lamp(TEXT("ShopWindow"),{-217,-151,178},FColor(174,217,255),2.4f,360);
    Lamp(TEXT("BackLamp"),{217,119,259},FColor(255,206,140),2.5f,276);

    auto Label = [&](const TCHAR* Name,const TCHAR* Caption,FVector P,float Yaw,float Size) {
        auto* Text = CreateDefaultSubobject<UTextRenderComponent>(FName(Name));
        Text->SetupAttachment(Room);
        Text->SetRelativeLocationAndRotation(P,FRotator(0,Yaw,0));
        Text->SetHorizontalAlignment(EHTA_Center);
        Text->SetVerticalAlignment(EVRTA_TextCenter);
        Text->SetWorldSize(Size);
        Text->SetTextRenderColor(FColor(255,230,167));
        Text->SetText(FText::FromString(Caption));
        Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return Text;
    };
    Label(TEXT("ExitSign"),TEXT("EXIT"),{-251,0,248},0,23);
    Label(TEXT("StoreName"),TEXT("PINE & FIN"),{85,0,59},180,24);
    Label(TEXT("Badge"),TEXT("MAYA"),{164,0,113},180,3.8f)->SetTextRenderColor(FColor(14,48,42));
}

void ATackleShop::BeginPlay()
{
    Super::BeginPlay();
    Room->SetVisibility(false,true);
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
    {
        if (GetNameSafe(It->GetStaticMeshComponent()->GetStaticMesh())!=TEXT("Hut")) continue;
        Hut = It->GetActorTransform();
        HasHut = true;
        auto Board = [&](FVector P,float Yaw,float Size) {
            auto* Part = NewObject<UStaticMeshComponent>(this);
            Part->SetStaticMesh(Sign);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetWorldTransform(FTransform(Hut.TransformRotation(FRotator(0,Yaw,0).Quaternion()),
                Hut.TransformPosition(P),FVector(Size)));
            Part->RegisterComponent();
        };
        Board({241,0,263},0,.86f);
        Board({-241,0,263},180,.86f);
        Board({0,185,158},90,.53f);
        break;
    }
}

ATackleShop::ETarget ATackleShop::Target(const ALakeWalker* P) const
{
    if (!HasHut || !P || P->IsSubmerged() || P->Backpack->IsOpen() || P->Fishing->IsPreviewing() ||
        !P->GetCharacterMovement()->IsMovingOnGround()) return ETarget::None;
    const auto View = P->GetControlRotation().Vector().GetSafeNormal2D();
    if (Inside)
    {
        const auto Local = P->GetActorLocation()-GetActorLocation();
        const auto Near = [&](FVector Object,float Range) {
            FVector D = Object-Local;
            return D.Size2D()<Range && FVector::DotProduct(View,D.GetSafeNormal2D())>.56f;
        };
        if (Near({-252,0,0},164)) return ETarget::Exit;
        if (Near({184,0,0},242)) return ETarget::Maya;
    }
    else
    {
        const auto Local = Hut.InverseTransformPosition(P->GetActorLocation());
        if (FMath::Abs(Local.X)>=240 && FMath::Abs(Local.X)<425 && FMath::Abs(Local.Y)<111 &&
            FMath::Abs(Local.Z-105)<86) return ETarget::Door;
    }
    return ETarget::None;
}

FString ATackleShop::Prompt(const ALakeWalker* P) const
{
    switch (Target(P))
    {
        case ETarget::Door: return TEXT("E   Enter tackle shop");
        case ETarget::Exit: return TEXT("E   Return to the lake");
        case ETarget::Maya: return TEXT("E   Talk to Maya   /   Buy & sell");
        default: break;
    }
    if (P->Backpack->IsOpen()) return FString();
    if (Inside) return TEXT("Walk up to Maya to trade   /   Use E at the door to leave");
    if (HasHut && !P->Fishing->IsEquipped() && !P->Fishing->IsPreviewing())
    {
        const FVector D = Hut.GetLocation()-P->GetActorLocation();
        if (D.Size2D()<840 && FVector::DotProduct(D.GetSafeNormal2D(),P->GetControlRotation().Vector())>.67f)
            return TEXT("Tackle shop   /   Use E at either end door");
    }
    return FString();
}

bool ATackleShop::Interact(ALakeWalker* P)
{
    const auto Action = Target(P);
    auto* PC = Cast<APlayerController>(P->GetController());
    if (Action==ETarget::None || !PC) return Inside;
    P->Drill->Cancel();
    P->Fishing->Stow();
    auto* Movement = P->GetCharacterMovement();
    Movement->StopMovementImmediately();
    if (Action==ETarget::Maya)
    {
        P->Backpack->Open(PC,UBackpackComponent::EPanel::Catalogue);
        return true;
    }
    const bool Enter = Action==ETarget::Door;
    if (Enter)
    {
        ReturnPoint = P->GetActorLocation();
        const float Side = Hut.InverseTransformPosition(ReturnPoint).X>0 ? 0.f : 180.f;
        ReturnView = FRotator(-6,Hut.Rotator().Yaw+Side,0);
    }
    Inside = Enter;
    Visitor = P;
    SetActorTickEnabled(Inside);
    Room->SetVisibility(Inside,true);
    P->SetBase(nullptr);
    P->SetActorLocation(Inside ? GetActorLocation()+FVector(-181,0,96) : ReturnPoint,
        false,nullptr,ETeleportType::TeleportPhysics);
    PC->SetControlRotation(Inside ? FRotator(-5,0,0) : ReturnView);
    Movement->SetMovementMode(MOVE_Falling);
    if (PC->PlayerCameraManager)
        PC->PlayerCameraManager->StartCameraFade(1.f,0.f,.32f,FLinearColor::Black);
    return true;
}

void ATackleShop::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Visitor.IsValid()) return;
    const float Side = Visitor->GetActorLocation().Y-Head->GetComponentLocation().Y;
    const float Turn = FMath::Clamp(-Side*.23f,-28.f,28.f);
    const float Nod = 2.f*FMath::Sin(GetWorld()->TimeSeconds*1.8f);
    Head->SetRelativeRotation(FMath::RInterpTo(Head->GetRelativeRotation(),FRotator(Nod,Turn,0),DeltaSeconds,5.f));
}
