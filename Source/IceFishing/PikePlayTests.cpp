#include "FishingComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "LakeGameMode.h"
#include "BackpackComponent.h"
#include "DrillComponent.h"
#include "FishAlmanac.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "UnrealClient.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
    class FTryPike final : public IAutomationLatentCommand
    {
        FAutomationTestBase& Test;
        TWeakObjectPtr<ALakeWalker> Pawn;
        TStrongObjectPtr<UFishAlmanac> Previous;
        FPackStorage Kit;
        int32 Level;
        FTransform Start;
        FRotator Facing;
        bool Enabled;
        bool Held = false;
        int32 Step = 0;
        float Next = 0;
        float Deadline = 0;
        int32 Warnings = 0;
        TWeakObjectPtr<AFishingHole> Hole;
        FLakePressure PriorPressure;
        int32 OriginalForced;

    public:
        FTryPike(FAutomationTestBase& T,ALakeWalker* P) : Test(T),Pawn(P),Previous(P->Fishing->Almanac),
            Kit(P->Backpack->Storage),Level(P->Backpack->RodLevel),Start(P->GetActorTransform()),
            Facing(P->GetControlRotation()),Enabled(P->Fishing->PikeTrial),OriginalForced(P->Fishing->Journal.ForcedSpecies)
        {}

        virtual bool Update() override
        {
            if (!Test.TestTrue(TEXT("Walker"),Pawn.IsValid())) return true;
            auto* Player = Pawn.Get();
            auto* World = Player->GetWorld();
            auto* Lake = World->GetAuthGameMode<ALakeGameMode>();
            auto* Rod = Player->Fishing;
            auto* PC = CastChecked<APlayerController>(Player->GetController());
            auto* Pack = Player->Backpack;
            auto& Box = Pack->Storage;
            const float Now = World->TimeSeconds;
            if (Next>Now) return false;
            const auto Press = [&](bool Down)
            {
                if (Held==Down) return;
                PC->InputKey(EKeys::LeftMouseButton,Down ? IE_Pressed : IE_Released,Down ? 1 : 0,false);
                Held=Down;
            };
            const auto Tap = [&](FKey Key)
            {
                PC->InputKey(Key,IE_Pressed,1,false);
                PC->InputKey(Key,IE_Released,0,false);
            };
            const auto Done = [&]()
            {
                Press(false);
                Rod->Stow();
                Rod->TestRolls.Reset();
                Rod->Almanac=Previous.Get();
                Rod->PikeTrial=Enabled;
                Rod->Journal.ForcedSpecies=OriginalForced;
                Box=Kit;
                Pack->RodLevel=Level;
                Player->SetActorTransform(Start,false,nullptr,ETeleportType::TeleportPhysics);
                PC->SetControlRotation(Facing);
                Lake->Pressure=PriorPressure;
                Player->Drill->Cancel();
                return true;
            };
            if (Step && Now>Deadline)
            {
                Test.AddError(FString::Printf(TEXT("Trial timed out at step %d, %s"),Step,*Rod->Prompt()));
                return Done();
            }
            const auto* Fight = Rod->Encounter();
            switch (Step)
            {
            case 0:
                PriorPressure=Lake->Pressure;
                Deadline=Now+60;
                Rod->Almanac=UFishAlmanac::Load(FString());
                Box.SetTrialKit(100,EBait::Minnows,3);
                Pack->RodLevel=2;
                Rod->PikeTrial=true;
                Rod->Journal.ForcedSpecies=4;
                Rod->TestRolls={99,99};
                Player->GetCharacterMovement()->StopMovementImmediately();
                Player->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
                Player->SetActorLocation(FVector(-9100,500,96),false,nullptr,ETeleportType::TeleportPhysics);
                PC->SetControlRotation(FRotator(-58,0,0));
                Next=Now+1;
                Step=20;
                return false;
            case 20:
                Player->Drill->Start();
                if (!Test.TestTrue(TEXT("Natural drill site"),Player->Drill->IsDrilling())) return Done();
                Next=Now+3;
                Step=1;
                return false;
            case 1:
                Hole=Player->Drill->AimedHole();
                if (!Test.TestTrue(TEXT("Aimed test hole"),Hole.IsValid() && Player->Drill->AimedHole()==Hole.Get()))
                    return Done();
                Tap(EKeys::F);
                Next=Now+.5f;
                break;
            case 2:
                Press(true);
                Press(false);
                break;
            case 3:
                if (!Fight || Fight->Phase!=FFishingFight::EPhase::Biting || !Fight->InTarget(Fight->Sweep(Now))) return false;
                Press(true);
                break;
            case 4:
                if (!Test.TestNotNull(TEXT("Live encounter"),Fight)) return Done();
                if (Fight->Phase==FFishingFight::EPhase::Biting) return false;
                if (Fight->Phase==FFishingFight::EPhase::Pulling)
                {
                    Press(false);
                    Tap(EKeys::R);
                    Next=Now+1.15f;
                    break;
                }
                if (!Test.TestTrue(TEXT("Active pike"),Fight->ActiveReel)) return Done();
                if (Fight->Resistance==FFishingFight::EPull::Warning && Held)
                {
                    if (++Warnings==1 && FParse::Param(FCommandLine::Get(),TEXT("LakePhotos")))
                        FScreenshotRequest::RequestScreenshot(TEXT("PikeWarning.png"),false,false);
                    Press(false);
                }
                else if (Fight->Resistance==FFishingFight::EPull::Calm || Fight->Resistance==FFishingFight::EPull::Tired)
                    Press(true);
                return false;
            case 5:
                Test.TestTrue(TEXT("Button landing and one debit"),Warnings>0 && Box.BaitCount()==2 &&
                    Box.FishCount(TEXT("Pike"))==1 && Rod->Almanac->Record(4).Landed==1);
                if (Lake->PressureTrial)
                    Test.TestEqual(TEXT("One pressure increase through the whole fight"),
                        Lake->Pressure.Penalty(Hole->GetActorLocation(),Now),3);
                if (FParse::Param(FCommandLine::Get(),TEXT("LakePhotos")))
                    FScreenshotRequest::RequestScreenshot(TEXT("PikeRecord.png"),false,false);
                Next=Now+4;
                break;
            case 6:
                Press(true);
                Press(false);
                break;
            case 7:
                if (!Fight) return false;
                Player->FallThroughIce();
                Player->FallThroughIce();
                Test.TestTrue(TEXT("Fall cancels once before first check"),Box.BaitCount()==1 &&
                    Box.FishCount(TEXT("Pike"))==1 && !Rod->HasLineOut() && Rod->Almanac->Record(4).Landed==1);
                if (Lake->PressureTrial)
                    Test.TestTrue(TEXT("Early cast added no pressure"),
                        Lake->Pressure.Penalty(Hole->GetActorLocation(),Now)<=3);
                Next=Now+2;
                break;
            default:
                Test.TestFalse(TEXT("Recovered"),Player->IsSubmerged());
                return Done();
            }
            ++Step;
            return false;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLivePikeTest,"IceFishing.Trials.LivePike",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FLivePikeTest::RunTest(const FString& Parameters)
{
    auto* World=GEngine->GameViewport->GetWorld();
    auto* Player=CastChecked<ALakeWalker>(World->GetFirstPlayerController()->GetPawn());
    ADD_LATENT_AUTOMATION_COMMAND(FTryPike(*this,Player));
    return true;
}
#endif
