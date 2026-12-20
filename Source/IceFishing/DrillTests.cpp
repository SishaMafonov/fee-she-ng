#include "DrillComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "LakeGameMode.h"
#include "BackpackComponent.h"
#include "ThinIce.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "UnrealClient.h"

namespace
{
    class FDrillSequence final : public IAutomationLatentCommand
    {
        FAutomationTestBase& Test;
        TWeakObjectPtr<ALakeWalker> Pawn;
        FVector Start, First;
        FRotator Facing;
        float Next = 0.f;
        int32 Step = 0;

        int32 Holes() const
        {
            int32 Count = 0;
            for (TActorIterator<AFishingHole> It(Pawn->GetWorld()); It; ++It) ++Count;
            return Count;
        }

        void Stand(FVector Location, FRotator View)
        {
            auto* Movement = Pawn->GetCharacterMovement();
            Movement->StopMovementImmediately();
            Movement->SetMovementMode(MOVE_Falling);
            Pawn->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
            Pawn->GetController()->SetControlRotation(View);
        }

        void Photo(const TCHAR* Name) const
        {
            if (FParse::Param(FCommandLine::Get(),TEXT("LakePhotos")))
                FScreenshotRequest::RequestScreenshot(FString(Name)+TEXT(".png"),false,false);
        }

    public:
        FDrillSequence(FAutomationTestBase& InTest, ALakeWalker* P) : Test(InTest), Pawn(P) {}

        virtual bool Update() override
        {
            if (!Test.TestTrue(TEXT("Walker present"),Pawn.IsValid())) return true;
            const float Time = Pawn->GetWorld()->GetTimeSeconds();
            if (Time < Next) return false;
            Next = Time + .42f;
            auto* PC = CastChecked<APlayerController>(Pawn->GetController());
            auto* Drill = Pawn->Drill;
            switch (Step++)
            {
            case 0:
                Start = Pawn->GetActorLocation();
                Facing = PC->GetControlRotation();
                Drill->Start();
                Test.TestFalse(TEXT("Land rejected"),Drill->IsDrilling());
                for (TActorIterator<AThinIce> It(Pawn->GetWorld()); It; ++It)
                {
                    if (!It->IsWeak()) continue;
                    Stand(It->GetActorLocation()+FVector(-330,0,96),FRotator(-58,0,0));
                    break;
                }
                break;
            case 1:
                Drill->Start();
                Test.TestFalse(TEXT("Weak ice rejected"),Drill->IsDrilling());
                Test.TestTrue(TEXT("Warned of weak ice"),Drill->Prompt().Contains(TEXT("Weak ice")));
                Stand(FVector(-9100,0,96),FRotator(-58,0,0));
                break;
            case 2:
                PC->InputKey(EKeys::E,IE_Pressed,1,false);
                break;
            case 3:
                Test.TestTrue(TEXT("Holding E operates auger"),Drill->IsDrilling() && Drill->Progress()>0);
                PC->InputKey(EKeys::E,IE_Released,0,false);
                break;
            case 4:
                Test.TestFalse(TEXT("Release cancels"),Drill->IsDrilling());
                Drill->Start();
                Pawn->Backpack->Open(PC);
                break;
            case 5:
                Test.TestFalse(TEXT("Backpack cancels"),Drill->IsDrilling());
                Pawn->Backpack->Close();
                Test.TestEqual(TEXT("No holes from cancelled actions"),Holes(),0);
                PC->InputKey(EKeys::E,IE_Pressed,1,false);
                Next = Time+1.6f;
                break;
            case 6:
                Photo(TEXT("Drilling"));
                Next = Time+1.75f;
                break;
            case 7:
                PC->InputKey(EKeys::E,IE_Released,0,false);
                Test.TestEqual(TEXT("Completed one hole"),Holes(),1);
                for (TActorIterator<AFishingHole> It(Pawn->GetWorld()); It; ++It)
                {
                    First = It->GetActorLocation();
                    Test.TestTrue(TEXT("Hole at aim point"),FVector::Dist(First,FVector(-8996,0,0)) < 5);
                    Test.TestTrue(TEXT("Water below ice"),It->WaterPoint().Z < 0);
                }
                Drill->Start();
                Test.TestFalse(TEXT("Duplicate rejected"),Drill->IsDrilling());
                Next = Time+1.7f;
                break;
            case 8:
                Test.TestNotNull(TEXT("Direct aim identifies hole"),Drill->AimedHole());
                Photo(TEXT("FishingHole"));
                break;
            case 9:
                PC->SetControlRotation(FRotator(-58,90,0));
                break;
            case 10:
                Drill->Start();
                Test.TestTrue(TEXT("Second position valid"),Drill->IsDrilling());
                Next = Time+3.f;
                break;
            case 11:
                Test.TestEqual(TEXT("Two persistent holes"),Holes(),2);
                PC->SetControlRotation(FRotator(-61,45,0));
                Next = Time+1.4f;
                break;
            case 12:
                Test.TestTrue(TEXT("Space between holes is not a fishing target"),Drill->Prompt().Contains(TEXT("Too close")));
                Photo(TEXT("FishingHoles"));
                break;
            case 13:
                Stand(First+FVector(0,0,97),Facing);
                break;
            case 14:
                Test.TestTrue(TEXT("Bore safe underfoot"),Pawn->GetCharacterMovement()->IsMovingOnGround() && !Pawn->IsSubmerged());
                Stand(Start,Facing);
                break;
            default:
                return true;
            }
            return false;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrillingTest,"IceFishing.Drill.FishingHoles",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FDrillingTest::RunTest(const FString& Parameters)
{
    auto* Client = GEngine->GameViewport;
    auto* PC = Client && Client->GetWorld() ? Client->GetWorld()->GetFirstPlayerController() : nullptr;
    auto* Player = PC ? Cast<ALakeWalker>(PC->GetPawn()) : nullptr;
    if (!TestNotNull(TEXT("Local walker"),Player)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FDrillSequence(*this, Player));
    return true;
}
#endif
