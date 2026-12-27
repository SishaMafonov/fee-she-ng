#include "ThinIce.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "LakeGameMode.h"
#include "BackpackComponent.h"
#include "Components/StaticMeshComponent.h"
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
    class FBreakThrough final : public IAutomationLatentCommand
    {
        FAutomationTestBase& Test;
        TWeakObjectPtr<ALakeWalker> Player;
        TWeakObjectPtr<AThinIce> Site;
        int32 Step = 0;
        float Next = 0;
        float Deadline = 0;
        FVector Start;
        FPackStorage Before;
        bool Local = false;
        int32 Jumps = 0;
        float JumpAt = 0;
        FRotator Facing;

        void Place(FVector Location, FRotator View)
        {
            auto* Move = Player->GetCharacterMovement();
            Move->StopMovementImmediately();
            Move->SetMovementMode(MOVE_Falling);
            Player->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
            Player->GetController()->SetControlRotation(View);
        }

        void Photo(const TCHAR* Name)
        {
            if (FParse::Param(FCommandLine::Get(),TEXT("LakePhotos")))
                FScreenshotRequest::RequestScreenshot(FString(Name)+TEXT(".png"),false,false);
        }

    public:
        FBreakThrough(FAutomationTestBase& InTest, ALakeWalker* Pawn, AThinIce* InSite)
            : Test(InTest), Player(Pawn), Site(InSite) {}

        virtual bool Update() override
        {
            if (!Player.IsValid() || !Site.IsValid())
            {
                Test.AddError(TEXT("Missing walker or ice"));
                return true;
            }
            const float Time = Player->GetWorld()->GetTimeSeconds();
            if (Step && Time>Deadline)
            {
                Test.AddError(FString::Printf(TEXT("Timeout at step %d, position %s"),
                    Step,*Player->GetActorLocation().ToString()));
                Place(Start,Facing);
                return true;
            }
            if (Time<Next) return false;
            const auto Center = Site->GetActorLocation();
            const auto Edge = Center + FVector(-555,0,96);
            switch (Step)
            {
                case 0:
                    Deadline = Time + 24;
                    Local = Player->GetWorld()->GetAuthGameMode<ALakeGameMode>()->RescueTrial;
                    Before = Player->Backpack->Storage;
                    if (Local)
                        for (int32 I=0; I<10; ++I) Player->Backpack->Storage.StoreFish(TEXT("Perch"));
                    Start = Player->GetActorLocation();
                    Facing = Player->GetController()->GetControlRotation();
                    Player->Backpack->Storage.Move(EPackItem::Rod, {9,0});
                    Test.AddInfo(TEXT("First weak site ") + Center.ToString());
                    Place(Edge, FRotator(-23,0,0));
                    Next = Time+.8f;
                    break;
                case 1:
                    Photo(TEXT("WeakIce"));
                    break;
                case 2:
                    Player->AddMovementInput(FVector::ForwardVector);
                    if (!Site->IsCracking()) return false;
                    Player->GetCharacterMovement()->StopMovementImmediately();
                    Next = Time+.18f;
                    break;
                case 3:
                    Test.TestTrue(TEXT("Visible warning"),Site->Fracture->IsVisible() && Site->IsCracking());
                    Photo(TEXT("CrackingIce"));
                    break;
                case 4:
                    Player->AddMovementInput(-FVector::ForwardVector);
                    if (Site->IsCracking()) return false;
                    Next = Time+1;
                    break;
                case 5:
                    Test.TestFalse(TEXT("Stepped away in time"),Site->IsBroken());
                    Place(Center + FVector(0,0,96),FRotator(-65,0,0));
                    break;
                case 6:
                    if (!Site->IsBroken())
                    {
                        if (Local && Site->IsCracking() && Jumps<2)
                        {
                            if (JumpAt==0) JumpAt = Time+.18f;
                            if (Time>=JumpAt && Player->GetCharacterMovement()->IsMovingOnGround())
                            {
                                Player->Jump();
                                ++Jumps;
                                JumpAt = Time+1.f;
                            }
                        }
                        if (Local && Player->GetCharacterMovement()->IsFalling() && Jumps>0)
                        {
                            Player->StopJumping();
                            Test.TestTrue(TEXT("Jump preserves stress"),Site->IsCracking());
                        }
                        return false;
                    }
                    if (Local) Test.TestEqual(TEXT("Repeated jumps"),Jumps,2);
                    Test.TestFalse(TEXT("Hole has no ice collision"),Site->Surface->IsCollisionEnabled());
                    Test.TestTrue(TEXT("Open water visible"),Site->Water->IsVisible());
                    break;
                case 7:
                    if (!Player->IsSubmerged()) return false;
                    Test.TestTrue(TEXT("Below ice"),Player->GetActorLocation().Z < -90.f);
                    break;
                case 8:
                    if (Player->IsSubmerged()) return false;
                    if (Local)
                    {
                        const float Range = FVector::Dist2D(Player->GetActorLocation(),Center);
                        Test.TestTrue(TEXT("Safe local rescue"),Range>580 && Range<1200 &&
                            Player->Backpack->Storage.Catch().Num()==10);
                    }
                    else Test.TestTrue(TEXT("Returned to shore"),FVector::Dist2D(Player->GetActorLocation(), Start)<10.f);
                    Test.TestTrue(TEXT("Kept backpack layout"), Player->Backpack->Storage.At({9,9})==EPackItem::Rod);
                    Player->Backpack->Storage.Move(EPackItem::Rod, {0,0});
                    Place(Edge,FRotator(-23,0,0));
                    Next = Time+1.1f;
                    break;
                case 9:
                    Photo(TEXT("BrokenIce"));
                    Test.TestTrue(TEXT("Open hole persists"),Site->IsBroken());
                    Next = Time+.35f;
                    break;
                case 10:
                    Player->GetCharacterMovement()->MaxWalkSpeed = 640.f;
                    break;
                case 11:
                    if (!Player->IsSubmerged())
                    {
                        Player->AddMovementInput(FVector::ForwardVector);
                        return false;
                    }
                    Test.TestTrue(TEXT("Sprint into existing hole"), Player->GetActorLocation().Z < -90.f);
                    break;
                case 12:
                    if (Player->IsSubmerged()) return false;
                    Test.TestTrue(TEXT("Recovered from second fall"),Local ?
                        FVector::Dist2D(Player->GetActorLocation(),Center)<1450 :
                        FVector::Dist2D(Player->GetActorLocation(), Start)<10.f);
                    Player->Backpack->Storage = Before;
                    Place(Start,Facing);
                    Next = Time+.85f;
                    break;
                default:
                    return true;
            }
            ++Step;
            return false;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FThinIceTest,"IceFishing.Hazards.ThinIce",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FThinIceTest::RunTest(const FString& Parameters)
{
    auto* Client = GEngine->GameViewport;
    auto* World = Client ? Client->GetWorld() : nullptr;
    auto* PC = World ? World->GetFirstPlayerController() : nullptr;
    auto* Player = PC ? Cast<ALakeWalker>(PC->GetPawn()) : nullptr;
    if (!TestNotNull(TEXT("Local walker"),Player)) return false;
    AThinIce* Site = nullptr;
    int32 Count = 0, Weak = 0;
    for (TActorIterator<AThinIce> It(World); It; ++It)
    {
        ++Count;
        const auto Center = It->GetActorLocation();
        TestTrue(TEXT("Clear starting zone"),FVector::Dist2D(Center,Player->GetActorLocation())>=3600.f);
        FHitResult Hit;
        World->LineTraceSingleByChannel(Hit,Center+FVector(0,0,100),Center-FVector(0,0,100),ECC_Visibility);
        TestTrue(TEXT("Solid independent plate"),Hit.GetComponent()==It->Surface);
        TestTrue(TEXT("Only weak sites show cracks"),It->Hairline->IsVisible()==It->IsWeak());
        TestTrue(TEXT("Sound cues assigned"),It->SplashSound && It->CrackSound);
        if (It->IsWeak())
        {
            ++Weak;
            if (!Site || (World->GetAuthGameMode<ALakeGameMode>()->RescueTrial ?
                Center.X > Site->GetActorLocation().X : Center.X < Site->GetActorLocation().X)) Site=*It;
        }
    }
    TestEqual(TEXT("Generated candidates"), Count, 56);
    TestEqual(TEXT("Weak sites per lake"), Weak, int32(AThinIce::WeakCount));
    if (!Site) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FBreakThrough(*this, Player, Site));
    return true;
}
#endif
