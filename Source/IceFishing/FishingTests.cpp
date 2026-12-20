#include "FishingComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "BackpackComponent.h"
#include "FishSpecies.h"
#include "Engine/SkeletalMesh.h"
#include "DrillComponent.h"
#include "LakeGameMode.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "UnrealClient.h"

namespace
{
    FString SpeciesId(USkeletalMeshComponent* Fish)
    {
        return Fish && Fish->SkeletalMesh ? Fish->SkeletalMesh->GetName().RightChop(3) : FString();
    }

    bool Playing(USkeletalMeshComponent* Fish, const TCHAR* Clip)
    {
        auto* Player = Fish ? Fish->GetSingleNodeInstance() : nullptr;
        return Player && Fish->IsVisible() && Fish->IsPlaying() && Player->GetCurrentAsset() &&
            Player->GetCurrentAsset()->GetName()==FString(TEXT("A_"))+SpeciesId(Fish)+TEXT("_")+Clip;
    }

    class FPreviewFish final : public IAutomationLatentCommand
    {
        FAutomationTestBase& Test;
        TWeakObjectPtr<ALakeWalker> Pawn;
        int32 Index = -1;
        float Next = 0;
        int32 InitialCount = 0;
        int32 InitialBait = 0;
        bool PhotoPending = false;
    public:
        FPreviewFish(FAutomationTestBase& InTest, ALakeWalker* P) : Test(InTest),Pawn(P) {}

        virtual bool Update() override
        {
            if (!Test.TestTrue(TEXT("Walker present"),Pawn.IsValid())) return true;
            const float Time = Pawn->GetWorld()->TimeSeconds;
            if (Time<Next) return false;
            auto* PC = CastChecked<APlayerController>(Pawn->GetController());
            auto* Fish = FindObjectFast<USkeletalMeshComponent>(Pawn.Get(),TEXT("CatchFish"));
            if (!Test.TestNotNull(TEXT("Skeletal fish"),Fish)) return true;
            auto Tap = [PC](FKey Key) {
                PC->InputKey(Key, IE_Pressed, 1, false);
                PC->InputKey(Key, IE_Released, 0, false);
            };
            const TCHAR* Names[] = {TEXT("Idle"),TEXT("Swim"),TEXT("Bite"),TEXT("Struggle"),TEXT("Caught"),TEXT("Flop")};
            constexpr int32 Slots = UE_ARRAY_COUNT(Names)+1;
            constexpr int32 End = LakeFish::Count*Slots;
            if (Index<0)
            {
                InitialCount = Pawn->Backpack->Storage.Catch().Num();
                InitialBait = Pawn->Backpack->Storage.BaitCount();
                Tap(EKeys::P);
            }
            else if (Index<End)
            {
                const auto& Entry = LakeFish::Species[Index/Slots];
                const int32 Slot = Index%Slots;
                const TCHAR* Clip = Names[Slot%UE_ARRAY_COUNT(Names)];
                if (!PhotoPending && Slot<Slots-1 && FParse::Param(FCommandLine::Get(),TEXT("LakePhotos")))
                {
                    FScreenshotRequest::RequestScreenshot(FString(Entry.Id)+TEXT("Preview")+Clip+TEXT(".png"),false,false);
                    PhotoPending = true;
                    Next = Time+.1f;
                    return false;
                }
                PhotoPending = false;
                Test.TestTrue(TEXT("Preview open"),Pawn->Fishing->IsPreviewing());
                Test.TestEqual(TEXT("Displayed mesh"),SpeciesId(Fish),FString(Entry.Id));
                Test.TestTrue(FString::Printf(TEXT("%s %s plays"),Entry.Id,Clip),Playing(Fish,Clip) && Fish->GetPosition()>0);
                if (Slot==0)
                {
                    Test.TestTrue(TEXT("Tail bone present"),Fish->GetBoneIndex(TEXT("Fan"))!=INDEX_NONE);
                    Test.TestTrue(TEXT("Species material"),Fish->GetMaterial(0) &&
                        Fish->GetMaterial(0)->GetName()==FString(TEXT("M_"))+Entry.Id);
                    Test.TestTrue(TEXT("Species label"),Pawn->Fishing->Prompt().Contains(Entry.Label));
                    if (SpeciesId(Fish)==TEXT("Angler"))
                    {
                        Test.TestTrue(TEXT("Articulated lure"),Fish->GetBoneIndex(TEXT("Lantern"))!=INDEX_NONE);
                        Test.TestTrue(TEXT("Luminous bulb"),Fish->GetMaterial(1) &&
                            Fish->GetMaterial(1)->GetName()==TEXT("M_Lantern"));
                    }
                    Test.TestTrue(TEXT("Correct body size"),FMath::Abs(Fish->SkeletalMesh->GetBounds().BoxExtent.X*2-Entry.Length)<2);
                }
                Tap(Slot==Slots-1 ? EKeys::Right : EKeys::LeftMouseButton);
            }
            else if (Index==End)
            {
                Test.TestEqual(TEXT("Next wraps"),SpeciesId(Fish),FString(LakeFish::Species[0].Id));
                Tap(EKeys::Left);
            }
            else if (Index==End+1)
            {
                Test.TestEqual(TEXT("Previous wraps"),SpeciesId(Fish),FString(LakeFish::Species[LakeFish::Count-1].Id));
                Tap(EKeys::P);
            }
            else
            {
                Test.TestFalse(TEXT("Preview closes"),Pawn->Fishing->IsPreviewing() || Fish->IsVisible());
                Test.TestTrue(TEXT("Normal size restored"),Fish->GetComponentScale().Equals(FVector::OneVector));
                Test.TestEqual(TEXT("Preview never awards a fish"),Pawn->Backpack->Storage.Catch().Num(),InitialCount);
                Test.TestEqual(TEXT("Preview is free"),Pawn->Backpack->Storage.BaitCount(),InitialBait);
                return true;
            }
            ++Index;
            Next = Time+(Index%Slots==0 ? .8f : .32f);
            return false;
        }
    };

    class FTryRod final : public IAutomationLatentCommand
    {
        FAutomationTestBase& Test;
        TWeakObjectPtr<ALakeWalker> Pawn;
        TWeakObjectPtr<AFishingHole> Bore;
        FVector Start, SwingPosition;
        FRotator Facing;
        FPackStorage InitialPack;
        int32 InitialRodLevel = 1;
        FString HookSpecies;
        float Landed = 0;
        bool FullContainer = false;
        int32 SpareCasts = 0;
        float Next = 0;
        int32 Step = 0;

        void Photo(const TCHAR* Name)
        {
            if (FParse::Param(FCommandLine::Get(),TEXT("LakePhotos")))
                FScreenshotRequest::RequestScreenshot(FString(Name)+TEXT(".png"),false,false);
        }

        void Stand(FVector Location, FRotator View)
        {
            auto* Movement = Pawn->GetCharacterMovement();
            Movement->StopMovementImmediately();
            Movement->SetMovementMode(MOVE_Falling);
            Pawn->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
            Pawn->GetController()->SetControlRotation(View);
        }

    public:
        FTryRod(FAutomationTestBase& InTest, ALakeWalker* P) : Test(InTest),Pawn(P) {}

        virtual bool Update() override
        {
            if (!Test.TestTrue(TEXT("Walker present"),Pawn.IsValid())) return true;
            const float Time = Pawn->GetWorld()->GetTimeSeconds();
            if (Time<Next) return false;
            Next = Time+.43f;
            auto* PC = CastChecked<APlayerController>(Pawn->GetController());
            auto* Rod = Pawn->Fishing;
            const int32 Jars = Pawn->Backpack->Storage.BaitCount();
            auto* CatchMesh = FindObjectFast<USkeletalMeshComponent>(Pawn.Get(),TEXT("CatchFish"));
            auto Restore = [&]() {
                Rod->TestRolls.Reset();
                Pawn->Backpack->Storage = InitialPack;
                Pawn->Backpack->RodLevel = InitialRodLevel;
                Pawn->Backpack->Close();
                Rod->Stow();
                Stand(Start,Facing);
                Step = -1;
            };
            auto Tap = [PC](FKey Key) {
                PC->InputKey(Key, IE_Pressed, 1, false);
                PC->InputKey(Key, IE_Released, 0, false);
            };
            switch (Step++)
            {
            case 0:
                Start = Pawn->GetActorLocation();
                InitialPack = Pawn->Backpack->Storage;
                InitialRodLevel = Pawn->Backpack->RodLevel;
                Pawn->Backpack->RodLevel = 1;
                Facing = PC->GetControlRotation();
                Tap(EKeys::F);
                Next = Time+.9f;
                break;
            case 1:
                Test.TestTrue(TEXT("F equips the rod"),Rod->IsEquipped());
                Photo(TEXT("RodReady"));
                break;
            case 2:
                Tap(EKeys::LeftMouseButton);
                break;
            case 3:
                Test.TestFalse(TEXT("Land is not a fishing hole"),Rod->HasLineOut());
                Stand(FVector(-9100,-500,96),FRotator(-58,0,0));
                break;
            case 4:
                Tap(EKeys::LeftMouseButton);
                break;
            case 5:
                Test.TestFalse(TEXT("Uncut ice is not a fishing hole"),Rod->HasLineOut());
                Pawn->Drill->Start();
                Test.TestFalse(TEXT("Auger stows the rod"),Rod->IsEquipped());
                Tap(EKeys::F);
                Next = Time+3.f;
                break;
            case 6:
                Test.TestFalse(TEXT("Cannot equip during drilling"),Rod->IsEquipped());
                Bore = Pawn->Drill->AimedHole();
                if (!Test.TestTrue(TEXT("Drilled a hole"),Bore.IsValid())) { Restore(); break; }
                Tap(EKeys::F);
                PC->SetControlRotation(FRotator(-58,16,0));
                Next = Time+.84f;
                break;
            case 7:
                Tap(EKeys::LeftMouseButton);
                break;
            case 8:
                Test.TestFalse(TEXT("Click beside the bore rejected"),Rod->HasLineOut());
                PC->SetControlRotation(FRotator(-58,0,0));
                break;
            case 9:
                Test.TestEqual(TEXT("Invalid casts cost nothing"),Jars,10);
                Photo(TEXT("RodTarget"));
                SwingPosition = Rod->HookPosition();
                break;
            case 10:
                Rod->TestRolls = {12,11};
                Tap(EKeys::LeftMouseButton);
                Next = Time+.87f;
                break;
            case 11:
                Test.TestTrue(TEXT("No hint during swing"),Rod->Prompt().IsEmpty());
                Test.TestTrue(TEXT("Selected correct hole"),Rod->CurrentHole()==Bore.Get());
                Test.TestTrue(TEXT("Bait in motion"),FVector::Dist(SwingPosition,Rod->HookPosition())>10.f);
                Photo(TEXT("RodSwing"));
                Next = Time+.53f;
                break;
            case 12:
                Test.TestTrue(TEXT("Hook centred above bore"),FVector::Dist2D(Rod->HookPosition(),Bore->WaterPoint())<2.f);
                Photo(TEXT("RodLowering"));
                Next = Time+1.f;
                break;
            case 13:
                Test.TestTrue(TEXT("No waiting countdown"),Rod->Prompt().IsEmpty());
                Test.TestEqual(TEXT("First submerged cast"),Jars,9);
                Test.TestTrue(TEXT("Fishing state"), Rod->IsFishing());
                Test.TestTrue(TEXT("Bait submerged at hole centre"),
                    FVector::Dist(Rod->HookPosition(),Bore->WaterPoint()-FVector(0,0,20))<1.f);
                Photo(TEXT("Fishing"));
                break;
            case 14:
                Tap(EKeys::LeftMouseButton);
                Next = Time+1.35f;
                break;
            case 15:
                Test.TestTrue(TEXT("Click retrieves line"),Rod->IsEquipped() && !Rod->HasLineOut());
                Tap(EKeys::LeftMouseButton);
                break;
            case 16:
                Test.TestTrue(TEXT("Can lower again"),Rod->HasLineOut());
                PC->SetControlRotation(FRotator(0,180,0));
                Next = Time+1.3f;
                break;
            case 17:
                Test.TestTrue(TEXT("One roll after withdrawal, none after cancelled swing"),
                    Rod->TestRolls.Num()==1 && !Bore->IsDepleted());
                Test.TestEqual(TEXT("Withdrawal costs one, cancelled swing costs nothing"),Jars,9);
                Test.TestFalse(TEXT("Turning away retrieves line"),Rod->HasLineOut());
                Tap(EKeys::F);
                break;
            case 18:
                Test.TestFalse(TEXT("F stows the rod"),Rod->IsEquipped());
                Tap(EKeys::F);
                break;
            case 19:
                Test.TestTrue(TEXT("Re-equipped before opening backpack"),Rod->IsEquipped());
                Pawn->Backpack->Open(PC);
                break;
            case 20:
                Test.TestTrue(TEXT("Opening backpack stows rod"),Pawn->Backpack->IsOpen() && !Rod->IsEquipped());
                Pawn->Backpack->Close();
                PC->SetControlRotation(FRotator(-58,0,0));
                Tap(EKeys::F);
                break;
            case 21:
                if (FullContainer)
                {
                    Rod->Stow();
                    Pawn->Backpack->RodLevel = 2;
                    Rod->Toggle();
                }
                // First check for the catch, final check for the full-box release.
                Rod->TestRolls = FullContainer ? TArray<int32>{99,99,99,0,99,11} : TArray<int32>{0,99,12};
                Tap(EKeys::LeftMouseButton);
                Next = Time+2.25f;
                break;
            case 22:
            {
                Test.TestEqual(TEXT("One jar starts the encounter"),Jars,FullContainer ? 0 : 8);
                const auto* Fight = Rod->Encounter();
                if (!Test.TestNotNull(TEXT("Waiting for a bite"),Fight)) { Restore(); break; }
                Test.TestTrue(TEXT("Last jar does not interrupt fishing"),Rod->Prompt().IsEmpty());
                Test.TestTrue(TEXT("Empty water before first check"),Fight->Checks==0 &&
                    Fight->SpeciesIndex==INDEX_NONE && !CatchMesh->IsVisible());
                if (!FullContainer) Photo(TEXT("FishWaiting"));
                Next = Fight->CheckAt(FullContainer ? 4 : 1)+.67f;
                break;
            }
            case 23:
            {
                const auto* Fight = Rod->Encounter();
                if (!Test.TestNotNull(TEXT("Approach"),Fight)) { Restore(); break; }
                Test.TestTrue(TEXT("No incoming fish hint"),Rod->Prompt().IsEmpty());
                Test.TestEqual(TEXT("Checks stop at first fish"),Fight->Checks,FullContainer ? 4 : 1);
                HookSpecies = SpeciesId(CatchMesh);
                Test.TestEqual(TEXT("Rare anglerfish at bait"),HookSpecies,FString(TEXT("Angler")));
                Test.TestTrue(TEXT("Swims toward bait"),Playing(CatchMesh,TEXT("Swim")));
                // Let seven passes go by, then hook on the upward stroke.
                Next = Fight->BiteAt+4.34f;
                break;
            }
            case 24:
                if (!Test.TestNotNull(TEXT("Encounter active"),Rod->Encounter())) { Restore(); break; }
                Test.TestTrue(TEXT("Biting after random wait"),Rod->Encounter()->Phase==FFishingFight::EPhase::Biting);
                Test.TestTrue(TEXT("Bites the hook"),Playing(CatchMesh,TEXT("Bite")));
                if (!FullContainer) Photo(TEXT("Bite"));
                Next = Rod->Encounter()->BiteAt+4.46f;
                break;
            case 25:
                Test.TestTrue(TEXT("Float dives with the green band"),Rod->Prompt().IsEmpty() &&
                    Rod->HookPosition().Z < Bore->WaterPoint().Z-29.f);
                // Invoke the press handler on this frame. Queuing another input
                // frame can overshoot the 84 ms band on slower test machines.
                Rod->Use();
                Photo(FullContainer ? TEXT("ReelStartLevel2") : TEXT("ReelStart"));
                Next = Time+.18f;
                break;
            case 26:
            {
                const auto* Fight = Rod->Encounter();
                if (!Fight)
                {
                    if (!Test.TestTrue(TEXT("Filled bar lands the fish"),Rod->Prompt().Contains(TEXT("caught an anglerfish"))))
                    {
                        Restore();
                        break;
                    }
                    Landed = Time;
                    Next = Time+1.35f;
                    break;
                }
                if (!Test.TestTrue(TEXT("Progress rises with repeated presses"),Time-Fight->HookedAt<45.f &&
                    Fight->Phase==FFishingFight::EPhase::Reeling && Fight->Progress>0 && Fight->Progress<100))
                    { Restore(); break; }
                if (!Fight->Clicks)
                {
                    Test.TestEqual(TEXT("Rod sets initial reel progress"),Fight->Progress,FullContainer ? 10 : 5);
                    Test.TestTrue(TEXT("Struggles on line"),Playing(CatchMesh,TEXT("Struggle")));
                }
                Test.TestTrue(TEXT("No early credit"),Pawn->Backpack->Storage.Catch().Num()==
                    (FullContainer ? int32(FPackStorage::FishCapacity) : InitialPack.Catch().Num()));
                if (!FullContainer && Fight->Clicks==30) Photo(TEXT("Reeling"));
                Tap(EKeys::LeftMouseButton);
                Next = Time+.11f;
                --Step;
                break;
            }
            case 27:
            {
                Test.TestEqual(TEXT("Reeling costs no extra jars"),Jars,FullContainer ? 0 : 8);
                const auto& Fish = Pawn->Backpack->Storage.Catch();
                Test.TestEqual(TEXT("Same fish from cast to landing"),SpeciesId(CatchMesh),HookSpecies);
                Test.TestTrue(TEXT("Result names catch"),Rod->Prompt().Contains(TEXT("caught an anglerfish")));
                Test.TestTrue(TEXT("One depletion draw at landing"),Rod->TestRolls.Num()==0 && Bore->IsDepleted()==FullContainer);
                if (FullContainer)
                {
                    Test.TestTrue(TEXT("Full box, depleted hole and empty bait shown together"),
                        Rod->Prompt().Contains(TEXT("Full box")) && Rod->Prompt().Contains(TEXT("moved on")) &&
                        Rod->Prompt().Contains(TEXT("Out of bait")));
                    Photo(TEXT("HoleDepleted"));
                    Test.TestTrue(TEXT("No extra fish"),Fish.Num()==FPackStorage::FishCapacity);
                    Next = Landed+2.72f;
                    Step = 34;
                    break;
                }
                Test.TestTrue(TEXT("Correct species stored"),Fish.Num()==InitialPack.Catch().Num()+1 && Fish.Last()==FName(*HookSpecies));
                Photo(TEXT("FishCaught"));
                Test.TestTrue(TEXT("Hanging catch"),Playing(CatchMesh,TEXT("Caught")));
                Next = Landed+3.04f;
                break;
            }
            case 28:
                Test.TestTrue(TEXT("Flops on ice"),Playing(CatchMesh,TEXT("Flop")));
                if (CatchMesh)
                {
                    const float TailHeight = CatchMesh->GetSocketLocation(TEXT("Fan")).Z;
                    Test.TestTrue(FString::Printf(TEXT("Tail clears ice at %.1f cm"),TailHeight),TailHeight>0);
                }
                Photo(TEXT("FishOnIce"));
                Next = Landed+4.2f;
                break;
            case 29:
                Test.TestFalse(TEXT("Stored fish hidden"),CatchMesh && CatchMesh->IsVisible());
                Test.TestFalse(TEXT("Ready for another cast"),Rod->HasLineOut());
                Test.TestEqual(TEXT("Only one fish awarded"),Pawn->Backpack->Storage.Catch().Num(),InitialPack.Catch().Num()+1);
                Rod->TestRolls = {0,0,12};
                Tap(EKeys::LeftMouseButton);
                Next = Time+2.25f;
                break;
            case 30:
                if (!Test.TestNotNull(TEXT("Second encounter"),Rod->Encounter())) { Restore(); break; }
                Next = Rod->Encounter()->CheckAt(1)+FFishingFight::ApproachSeconds+.26f;
                break;
            case 31:
                Rod->Use();
                Next = Time+.15f;
                break;
            case 32:
                if (const auto* Fight = Rod->Encounter())
                {
                    Test.TestTrue(TEXT("Second fish hooked"),Fight->Phase==FFishingFight::EPhase::Reeling);
                    if (Time-Fight->HookedAt<2.f)
                    {
                        Next = Fight->HookedAt+2.1f;
                        --Step;
                        break;
                    }
                    Test.TestEqual(TEXT("Still hooked with one point left"),Fight->Progress,1);
                    Photo(TEXT("ReelLow"));
                    Next = Fight->HookedAt+2.85f;
                }
                else Test.AddError(TEXT("Lost fish before reaching zero"));
                break;
            case 33:
                Test.TestEqual(TEXT("Escaped fish uses one jar"),Jars,7);
                Test.TestFalse(TEXT("Escaped fish hidden"),CatchMesh && CatchMesh->IsVisible());
                Test.TestTrue(TEXT("No follow-up click loses fish"),Rod->Prompt().Contains(TEXT("wiggled free")) &&
                    Rod->TestRolls.Num()==0 && !Bore->IsDepleted());
                Test.TestEqual(TEXT("No fish awarded on escape"),Pawn->Backpack->Storage.Catch().Num(),InitialPack.Catch().Num()+1);
                Next = Time+1.4f;
                Step = 38;
                break;
            case 34:
                Test.TestTrue(TEXT("Released fish dives"),Playing(CatchMesh,TEXT("Swim")));
                Photo(TEXT("FishRelease"));
                Next = Landed+4.2f;
                break;
            case 35:
                Test.TestFalse(TEXT("Release ends"),Rod->HasLineOut() || (CatchMesh && CatchMesh->IsVisible()));
                Tap(EKeys::LeftMouseButton);
                Test.TestTrue(TEXT("Eleventh cast blocked with restock hint"),Jars==0 && !Rod->HasLineOut() &&
                    Rod->Prompt().Contains(TEXT("Out of bait")) && Rod->Prompt().Contains(TEXT("red hut")));
                Photo(TEXT("NoBait"));
                break;
            case 36:
                Tap(EKeys::F);
                Tap(EKeys::F);
                Tap(EKeys::LeftMouseButton);
                break;
            case 37:
                Test.TestTrue(TEXT("Re-equipping cannot refill bait"),Jars==0 && Rod->IsEquipped() && !Rod->HasLineOut());
                Test.TestTrue(TEXT("Restock"),Pawn->Backpack->Storage.BuyJars(2));
                Tap(EKeys::LeftMouseButton);
                Step = 45;
                break;
            case 38:
                // Test four misses, a catfish escape and four early withdrawals.
                if (SpareCasts==0) Rod->TestRolls = {99,99,99,99,12};
                else if (SpareCasts==1) Rod->TestRolls = {0,94,12};
                else Rod->TestRolls = {12};
                Tap(EKeys::LeftMouseButton);
                Next = Time+2.25f;
                break;
            case 39:
                ++SpareCasts;
                if (!Test.TestTrue(TEXT("Repeat cast submerged"),Rod->IsFishing())) { Restore(); break; }
                Test.TestEqual(TEXT("Repeat cast cost"),Jars,7-SpareCasts);
                if (SpareCasts==1)
                {
                    Next = Rod->Encounter()->StartedAt+17;
                    break;
                }
                if (SpareCasts==2)
                {
                    Next = Rod->Encounter()->CheckAt(1)+FFishingFight::ApproachSeconds+.26f;
                    Step = 42;
                    break;
                }
                Tap(EKeys::LeftMouseButton);
                Next = Time+1.35f;
                if (SpareCasts==6)
                {
                    for (int32 I=Pawn->Backpack->Storage.Catch().Num(); I<FPackStorage::FishCapacity; ++I)
                        Pawn->Backpack->Storage.StoreFish(TEXT("Perch"));
                    FullContainer = true;
                }
                Step = SpareCasts<6 ? 38 : 21;
                break;
            case 40:
                if (!Test.TestTrue(TEXT("Three misses keep the line out"),Rod->IsFishing() &&
                    Rod->Encounter()->Checks==3 && !CatchMesh->IsVisible() && Rod->Prompt().IsEmpty())) { Restore(); break; }
                Photo(TEXT("WaitingForFish"));
                Next = Rod->Encounter()->StartedAt+20.4f;
                break;
            case 41:
                Test.TestTrue(TEXT("Four misses end the attempt"),!Rod->IsFishing() && Rod->TestRolls.Num()==0 &&
                    Rod->Prompt().Contains(TEXT("Sneaky fish")) && Jars==6 && !CatchMesh->IsVisible());
                Photo(TEXT("NoFish"));
                Next = Time+1.2f;
                Step = 38;
                break;
            case 42:
                Test.TestTrue(TEXT("Catfish can bite on starter rod"),Playing(CatchMesh,TEXT("Bite")) &&
                    SpeciesId(CatchMesh)==TEXT("Catfish"));
                Rod->Use();
                break;
            case 43:
                Test.TestTrue(TEXT("Catfish overpowers the rod"),Rod->IsFishing() &&
                    Rod->Encounter()->Phase==FFishingFight::EPhase::BreakingFree && Rod->Prompt().IsEmpty());
                Photo(TEXT("HeavyFish"));
                Tap(EKeys::LeftMouseButton);
                Next = Time+1.6f;
                break;
            case 44:
                Test.TestTrue(TEXT("Heavy fish escapes without a catch"),!Rod->IsFishing() && Jars==5 &&
                    Pawn->Backpack->Storage.Catch().Num()==InitialPack.Catch().Num()+1 &&
                    Rod->Prompt().Contains(TEXT("Catfish got away")) && Rod->Prompt().Contains(TEXT("level 2")) &&
                    !Bore->IsDepleted() && Rod->TestRolls.Num()==0);
                Photo(TEXT("HeavyEscape"));
                Next = Time+1.2f;
                Step = 38;
                break;
            case 45:
                Test.TestTrue(TEXT("Depleted hole stays closed without charging bait"),
                    !Rod->HasLineOut() && Jars==2 && Rod->Prompt().Contains(TEXT("moved on")));
                Photo(TEXT("EmptyHole"));
                break;
            case 46:
                Tap(EKeys::F);
                PC->SetControlRotation(FRotator(-58,90,0));
                break;
            case 47:
                Pawn->Drill->Start();
                Test.TestTrue(TEXT("Turning in place cannot bypass depletion"),
                    !Pawn->Drill->IsDrilling() && Pawn->Drill->Prompt().Contains(TEXT("8 metres")));
                Stand(FVector(-9100,-1500,96),FRotator(-58,0,0));
                Next = Time+1.f;
                break;
            case 48:
                Pawn->Drill->Start();
                Test.TestTrue(TEXT("Fresh ice allows drilling"),Pawn->Drill->IsDrilling());
                Next = Time+3.f;
                break;
            case 49:
                if (!Test.TestNotNull(TEXT("New hole"),Pawn->Drill->AimedHole())) { Restore(); break; }
                Test.TestFalse(TEXT("New hole has fish"),Pawn->Drill->AimedHole()->IsDepleted());
                Rod->TestRolls = {0,99};
                Tap(EKeys::F);
                Tap(EKeys::LeftMouseButton);
                Next = Time+2.7f;
                break;
            case 50:
                Test.TestTrue(TEXT("Fishing resumes at the new hole"),Rod->IsFishing() && Jars==1);
                Tap(EKeys::F);
                break;
            case 51:
                Test.TestFalse(TEXT("F stowed the rod"),Rod->IsEquipped());
                Test.TestEqual(TEXT("Stowing a paid cast rolls exactly once"),Rod->TestRolls.Num(),1);
                Test.TestTrue(TEXT("Zero roll depletes fresh hole"),
                    Pawn->Drill->AimedHole() && Pawn->Drill->AimedHole()->IsDepleted());
                Restore();
                break;
            default:
                return true;
            }
            return false;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFishPreviewTest,"IceFishing.Fishing.FishPreview",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FFishPreviewTest::RunTest(const FString& Parameters)
{
    auto* Client = GEngine->GameViewport;
    auto* PC = Client && Client->GetWorld() ? Client->GetWorld()->GetFirstPlayerController() : nullptr;
    auto* Player = PC ? Cast<ALakeWalker>(PC->GetPawn()) : nullptr;
    if (!TestNotNull(TEXT("Local walker"),Player)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FPreviewFish(*this, Player));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFightTimingTest,"IceFishing.Fishing.Timing",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FFightTimingTest::RunTest(const FString& Parameters)
{
    int32 Frequency[LakeFish::Count] = {};
    for (int32 Roll=0; Roll<100; ++Roll) ++Frequency[LakeFish::Draw(Roll)];
    for (int32 I=0; I<LakeFish::Count; ++I)
    {
        TestTrue(LakeFish::Species[I].Label,Frequency[I]>0 && Frequency[I]==LakeFish::Species[I].Weight);
    }
    using Result = FFishingFight::EResult;
    using Phase = FFishingFight::EPhase;
    FFishingFight Fight;
    int32 Rolls = 0;
    auto Miss = [&]() { ++Rolls; return 99; };
    auto Hit = []() { return 0; };
    Fight.Begin(10,1);
    for (int32 I=1; I<=4; ++I)
    {
        const float Deadline = 10.f+5.f*I;
        TestTrue(TEXT("No roll before deadline"),Fight.Step(Deadline-.01f,false,Miss)==Result::Continue && Rolls==I-1);
        const auto Outcome = Fight.Step(Deadline,false,Miss);
        TestTrue(TEXT("One roll per deadline"),Rolls==I && Fight.SpeciesIndex==INDEX_NONE &&
            Outcome==(I==4 ? Result::NoFish : Result::Continue));
        if (I<4) Fight.Step(Deadline,false,Miss);
    }
    TestEqual(TEXT("No species draw on empty cast"),Rolls,4);
    Fight.Begin(0,1);
    TestTrue(TEXT("Can withdraw while waiting"),Fight.Step(4.95f,true,Miss)==Result::Withdraw && Rolls==4);
    Rolls = 0;
    Fight.Begin(0,1);
    auto LastChance = [&]() { return ++Rolls<=3 ? FFishingFight::FishChance : FFishingFight::FishChance-1; };
    TestTrue(TEXT("Delayed tick includes final chance"),Fight.Step(20,false,LastChance)==Result::Continue &&
        Fight.Checks==4 && Rolls==5 && Fight.Phase==Phase::Approaching);
    Fight.Step(21.5f,false,LastChance);
    TestTrue(TEXT("Final fish can bite after search ends"),Fight.Phase==Phase::Biting && Rolls==5);

    auto StartBite = [&](int32 Level, int32 SpeciesRoll=0)
    {
        Fight.Begin(0,Level);
        int32 Draws = 0;
        Fight.Step(5,false,[&]() { return ++Draws==1 ? 0 : SpeciesRoll; });
        TestTrue(TEXT("Successful roll draws one species"),Draws==2 && Fight.Checks==1 &&
            Fight.SpeciesIndex==LakeFish::Draw(SpeciesRoll));
    };
    StartBite(1);
    TestTrue(TEXT("Halfway through fast sweep"),FMath::IsNearlyEqual(Fight.Sweep(Fight.BiteAt+.3f),.5f,.001f));
    TestTrue(TEXT("Before green"),Fight.Step(Fight.BiteAt+.257f,true,Hit)==Result::Early);
    StartBite(1);
    TestTrue(TEXT("Inside top edge"),Fight.Step(Fight.BiteAt+.259f,true,Hit)==Result::Continue && Fight.Phase==Phase::Reeling);
    StartBite(1);
    TestTrue(TEXT("Inside bottom edge"),Fight.Step(Fight.BiteAt+.341f,true,Hit)==Result::Continue && Fight.Phase==Phase::Reeling);
    StartBite(1);
    TestTrue(TEXT("After green"),Fight.Step(Fight.BiteAt+.343f,true,Hit)==Result::Late);
    StartBite(1);
    TestTrue(TEXT("Reverses at bottom"),FMath::IsNearlyEqual(Fight.Sweep(Fight.BiteAt+.6f),1.f,.001f));
    TestTrue(TEXT("Climbs at same speed"),FMath::IsNearlyEqual(Fight.Sweep(Fight.BiteAt+.75f),.75f,.001f));
    TestTrue(TEXT("Reverses at top"),FMath::IsNearlyZero(Fight.Sweep(Fight.BiteAt+1.2f),.001f));
    TestTrue(TEXT("Early on return"),Fight.Step(Fight.BiteAt+.857f,true,Hit)==Result::Early);
    StartBite(1);
    TestTrue(TEXT("Late on return"),Fight.Step(Fight.BiteAt+.943f,true,Hit)==Result::Late);
    StartBite(1);
    Rolls = 0;
    for (int32 Pass=0; Pass<17; ++Pass)
    {
        const float Centre = Fight.BiteAt+.3f+.6f*Pass;
        TestTrue(TEXT("Can wait through green"),Fight.Step(Centre,false,Miss)==Result::Continue &&
            Fight.Phase==Phase::Biting && Fight.InTarget(Fight.Sweep(Centre)));
        FFishingFight Strike = Fight;
        TestTrue(TEXT("Each crossing can hook the fish"),Strike.Step(Centre,true,Miss)==Result::Continue &&
            Strike.Phase==Phase::Reeling && Strike.Progress==5);
    }
    TestTrue(TEXT("Same fish until timeout"),Fight.Step(Fight.BiteAt+9.99f,false,Miss)==Result::Continue &&
        Fight.Phase==Phase::Biting && Fight.Checks==1 && Rolls==0);
    TestTrue(TEXT("Ten seconds without a click loses fish"),Fight.Step(Fight.BiteAt+10.f,false,Miss)==Result::Missed);
    TestTrue(TEXT("No strike after timeout"),Fight.Step(Fight.BiteAt+10.5f,true,Miss)==Result::Missed);
    auto Hook = [&](int32 Level)
    {
        StartBite(Level);
        TestTrue(TEXT("Centre hooks"),Fight.Step(Fight.BiteAt+.3f,true,Hit)==Result::Continue && Fight.Phase==Phase::Reeling);
        TestEqual(TEXT("Start with five points per rod level"),Fight.Progress,5*Level);
    };
    for (int32 Level=2; Level<=5; ++Level) Hook(Level);
    Hook(1);
    const float T = Fight.HookedAt;
    TestTrue(TEXT("No early decay"),Fight.Step(T+.49f,false,Hit)==Result::Continue && Fight.Progress==5);
    TestTrue(TEXT("Half second costs one"),Fight.Step(T+.5f,false,Hit)==Result::Continue && Fight.Progress==4);
    TestTrue(TEXT("Press adds one"),Fight.Step(T+.5f,true,Hit)==Result::Continue && Fight.Progress==5);
    TestTrue(TEXT("Delayed frame catches up"),Fight.Step(T+2.01f,false,Hit)==Result::Continue && Fight.Progress==2);
    TestTrue(TEXT("Press between ticks"),Fight.Step(T+2.49f,true,Hit)==Result::Continue && Fight.Progress==3);
    TestTrue(TEXT("Press does not reset clock"),Fight.Step(T+2.51f,false,Hit)==Result::Continue && Fight.Progress==2);
    Hook(1);
    TestTrue(TEXT("One point left"),Fight.Step(T+2.49f,false,Hit)==Result::Continue && Fight.Progress==1);
    TestTrue(TEXT("Zero beats a simultaneous click"),Fight.Step(T+2.5f,true,Hit)==Result::TooSlow && Fight.Progress==0);
    Hook(1);
    for (int32 I=1; I<=60; ++I)
        TestTrue(TEXT("Two clicks per second hold steady"),Fight.Step(T+I*.5f,true,Hit)==Result::Continue && Fight.Progress==5);
    TestTrue(TEXT("Idle after extended fight loses fish"),Fight.Step(T+57.f,false,Hit)==Result::TooSlow && Fight.Progress==0);
    Hook(2);
    TestTrue(TEXT("Upgrade adds two"),Fight.Step(T+.2f,true,Hit)==Result::Continue && Fight.Progress==12);
    TestTrue(TEXT("Upgraded rod still drains"),Fight.Step(T+.5f,false,Hit)==Result::Continue && Fight.Progress==11);
    for (int32 I=0; I<44; ++I) Fight.Step(T+.5f,true,Hit);
    TestEqual(TEXT("Just below goal"),Fight.Progress,99);
    TestTrue(TEXT("Overfill clamps to 100 and lands"),Fight.Step(T+.5f,true,Hit)==Result::Caught && Fight.Progress==100);

    int32 SpeciesRoll = 0;
    for (const auto& Entry : LakeFish::Species)
    {
        for (int32 Level : {1,2})
        {
            StartBite(Level,SpeciesRoll);
            Fight.Step(T,true,Hit);
            if (Level<Entry.MinRodLevel)
            {
                TestTrue(Entry.Label,Fight.Phase==Phase::BreakingFree);
                Fight.Step(T+.8f,true,Hit);
                TestTrue(TEXT("Clicks cannot save an overloaded rod"),Fight.Step(T+1.7f,true,Hit)==Result::TooHeavy);
            }
            else
            {
                // Four presses per second against two points of drain per second.
                const int32 Presses = Level==1 ? 189 : 60;
                for (int32 I=1; I<Presses; ++I)
                    TestTrue(Entry.Label,Fight.Step(T+I*.25f,true,Hit)==Result::Continue);
                TestTrue(Entry.Label,Fight.Step(T+Presses*.25f,true,Hit)==Result::Caught && Fight.Progress==100);
            }
        }
        SpeciesRoll += Entry.Weight;
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFishingTest,"IceFishing.Fishing.RodAndHook",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FFishingTest::RunTest(const FString& Parameters)
{
    auto* Client = GEngine->GameViewport;
    auto* PC = Client && Client->GetWorld() ? Client->GetWorld()->GetFirstPlayerController() : nullptr;
    auto* Player = PC ? Cast<ALakeWalker>(PC->GetPawn()) : nullptr;
    if (!TestNotNull(TEXT("Local walker"),Player)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FTryRod(*this, Player));
    return true;
}
#endif
