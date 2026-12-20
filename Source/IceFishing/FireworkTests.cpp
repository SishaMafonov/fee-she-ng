#include "FireworkComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "BackpackComponent.h"
#include "DrillComponent.h"
#include "LakeGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "UnrealClient.h"

class FFireworkSequence final : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    TWeakObjectPtr<ALakeWalker> Pawn;
    FVector Start;
    FRotator Facing, Before;
    FPackStorage Saved;
    bool OnIce;
    float Next = 0, Ignition = 0;
    int32 Step = 0;

    void Photo(const TCHAR* Name)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("LakePhotos")))
            FScreenshotRequest::RequestScreenshot(FString(Name)+TEXT(".png"),false,false);
    }

    void Stand(FVector Location, FRotator View)
    {
        Pawn->GetCharacterMovement()->StopMovementImmediately();
        Pawn->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
        Pawn->SetActorLocation(Location,false,nullptr,ETeleportType::TeleportPhysics);
        Pawn->GetController()->SetControlRotation(View);
    }

public:
    FFireworkSequence(FAutomationTestBase& InTest, ALakeWalker* P, bool Ice) : Test(InTest),Pawn(P),OnIce(Ice) {}

    virtual bool Update() override
    {
        if (!Test.TestTrue(TEXT("Walker present"),Pawn.IsValid())) return true;
        const float Time = Pawn->GetWorld()->TimeSeconds;
        if (Time < Next) return false;
        Next = Time+.35f;
        auto* PC = CastChecked<APlayerController>(Pawn->GetController());
        auto* Show = Pawn->Firework;
        auto& Pack = Pawn->Backpack->Storage;
        using Phase = UFireworkComponent::EPhase;
        FVector Point;
        switch (Step++)
        {
            case 0:
                Start = Pawn->GetActorLocation();
                Facing = PC->GetControlRotation();
                Saved = Pack;
                Pack = FPackStorage();
                Stand(OnIce ? FVector(-9100,-400,96) : Start,FRotator(-6,0,0));
                Show->Place();
                Test.TestTrue(TEXT("Cannot place midair"),Pack.HasFirework());
                break;
            case 1:
                Test.TestTrue(TEXT("Open ground is valid"),Show->Ready() && Show->FindSpot(Point) &&
                    (OnIce ? FMath::Abs(Point.Z)<2 : Point.Z>0));
                Pawn->Backpack->Open(PC);
                Show->Place();
                Test.TestTrue(TEXT("No placing from the menu"),Pack.HasFirework());
                Pawn->Backpack->Close();
                break;
            case 2:
                PC->InputKey(EKeys::One,IE_Pressed,1,false);
                break;
            case 3:
                PC->InputKey(EKeys::One,IE_Released,0,false);
                Test.TestTrue(TEXT("One places a single mesh"),Show->Rocket && Show->Phase==Phase::Placed && !Pack.HasFirework());
                Test.TestTrue(TEXT("Light prompt"),Show->Prompt().Contains(TEXT("Light")));
                Photo(OnIce ? TEXT("FireworkOnIce") : TEXT("FireworkPlaced"));
                break;
            case 4:
                Before = PC->GetControlRotation();
                PC->SetControlRotation(FRotator(0,180,0));
                Test.TestFalse(TEXT("Facing away cannot light"),Show->Light());
                PC->SetControlRotation(Before);
                PC->InputKey(EKeys::E,IE_Pressed,1,false);
                break;
            case 5:
                PC->InputKey(EKeys::E,IE_Released,0,false);
                Ignition = Show->LitAt;
                Test.TestTrue(TEXT("E lights once without drilling"),Show->Phase==Phase::Fuse && !Show->Light() &&
                    !Pawn->Drill->IsDrilling() && !Pawn->InputEnabled());
                Next = Ignition+2.35f;
                break;
            case 6:
                Photo(TEXT("FireworkCountdown"));
                Next = Ignition+4.8f;
                break;
            case 7:
                Test.TestTrue(TEXT("Still grounded before five seconds"),Show->Phase==Phase::Fuse &&
                    Show->Rocket && Show->Rocket->GetComponentLocation().Equals(Show->Base));
                Photo(TEXT("FireworkFuse"));
                Next = Ignition+5.25f;
                break;
            case 8:
                Test.TestTrue(TEXT("Airborne after five seconds"),Show->Phase==Phase::Flight &&
                    Show->Rocket && Show->Rocket->GetComponentLocation().Z>Show->Base.Z);
                Next = Ignition+5.92f;
                break;
            case 9:
                Photo(TEXT("FireworkRise"));
                Next = Ignition+7.41f;
                break;
            case 10:
                Test.TestTrue(TEXT("Single burst in view"),Show->Phase==Phase::Burst && !Show->Rocket &&
                    PC->GetControlRotation().GetNormalized().Pitch>50);
                Photo(TEXT("FireworkBurst"));
                Next = Ignition+8.08f;
                break;
            case 11:
                Photo(TEXT("FireworkEmbers"));
                Next = Ignition+10.55f;
                break;
            case 12:
                Test.TestTrue(TEXT("Control and aim restored"),Pawn->InputEnabled() && PC->GetControlRotation().Equals(Before,.1f));
                Show->Place();
                Test.TestTrue(TEXT("No second rocket"),Show->Phase==Phase::Idle && !Show->Rocket && !Pack.HasFirework());
                Test.TestEqual(TEXT("Bait untouched"),Pack.BaitCount(),10);
                Pack = Saved;
                Stand(Start,Facing);
                break;
            default:
                return true;
        }
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStarburstTest,"IceFishing.Fireworks.Launch",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FStarburstTest::RunTest(const FString& Parameters)
{
    auto* Client = GEngine->GameViewport;
    auto* PC = Client && Client->GetWorld() ? Client->GetWorld()->GetFirstPlayerController() : nullptr;
    auto* Player = PC ? Cast<ALakeWalker>(PC->GetPawn()) : nullptr;
    if (!TestNotNull(TEXT("Local walker"),Player)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FFireworkSequence(*this,Player,true));
    ADD_LATENT_AUTOMATION_COMMAND(FFireworkSequence(*this,Player,false));
    return true;
}
#endif
