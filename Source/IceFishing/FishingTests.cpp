#include "FishingComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "BackpackComponent.h"
#include "FishAlmanac.h"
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
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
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

    // Exercise real save/load without reading or changing the player's catches.
    struct FTestAlmanac
    {
        const FString Slot = TEXT("AlmanacTest_")+FGuid::NewGuid().ToString();
        TWeakObjectPtr<UFishingComponent> Rod;
        TStrongObjectPtr<UFishAlmanac> Original;

        explicit FTestAlmanac(ALakeWalker* P) : Rod(P->Fishing), Original(Rod->Almanac) { Reload(); }
        void Reload() { Rod->Almanac = UFishAlmanac::Load(Slot); }
        ~FTestAlmanac()
        {
            if (Rod.IsValid()) Rod->Almanac = Original.Get();
            if (UGameplayStatics::DoesSaveGameExist(Slot,0)) UGameplayStatics::DeleteGameInSlot(Slot,0);
        }
    };

    class FAlmanacVisit final : public IAutomationLatentCommand
    {
        FAutomationTestBase& Test;
        TWeakObjectPtr<ALakeWalker> Pawn;
        FTestAlmanac Saves;
        int32 Step = 0;
        float Next = 0;

        void Photo(const TCHAR* Name)
        {
            if (FParse::Param(FCommandLine::Get(),TEXT("LakePhotos")))
                FScreenshotRequest::RequestScreenshot(FString(Name)+TEXT(".png"),true,false);
        }

    public:
        FAlmanacVisit(FAutomationTestBase& T, ALakeWalker* P) : Test(T),Pawn(P),Saves(P) {}

        virtual bool Update() override
        {
            if (!Test.TestTrue(TEXT("Walker present"),Pawn.IsValid())) return true;
            const float Time = Pawn->GetWorld()->TimeSeconds;
            if (Time<Next) return false;
            Next = Time+.55f;
            auto* PC = CastChecked<APlayerController>(Pawn->GetController());
            auto* Rod = Pawn->Fishing;
            auto* Pack = Pawn->Backpack;
            auto* Book = Rod->Almanac;
            auto Focus = FSlateApplication::Get().GetKeyboardFocusedWidget();
            if (Pack->IsAlmanacOpen() && !Test.TestTrue(TEXT("Almanac focused"),
                Focus.IsValid() && Focus->GetType()==TEXT("SFishAlmanac")))
            {
                Pack->Close();
                return true;
            }
            auto Key = [&](FKey K) {
                if (!Focus.IsValid()) return;
                Focus->OnKeyDown(Focus->GetCachedGeometry(),FKeyEvent(K,FModifierKeysState(),0,false,0,0));
            };
            auto Tap = [&](FKey K) {
                PC->InputKey(K,IE_Pressed,1,false);
                PC->InputKey(K,IE_Released,0,false);
            };
            auto* Fish = FindObjectFast<USkeletalMeshComponent>(Pawn.Get(),TEXT("CatchFish"));
            switch (Step++)
            {
            case 0:
                Test.TestFalse(TEXT("New lake is locked"),Rod->IsNextLevelUnlocked());
                Test.TestFalse(TEXT("Invalid catch rejected"),Book->RecordCatch(INDEX_NONE));
                Tap(EKeys::P);
                break;
            case 1:
                if (!Test.TestTrue(TEXT("P opens almanac"),Pack->IsAlmanacOpen())) return true;
                Test.TestTrue(TEXT("Modal input"),PC->IsMoveInputIgnored() && PC->IsLookInputIgnored() && PC->bShowMouseCursor);
                Key(EKeys::Enter);
                Rod->NextFish();
                Rod->Use();
                Test.TestTrue(TEXT("Locked fish stay hidden"),Pack->IsAlmanacOpen() && !Rod->IsPreviewing() &&
                    !Fish->IsVisible() && Book->Count()==0);
                Photo(TEXT("AlmanacEmpty"));
                break;
            case 2:
                Key(EKeys::P);
                Test.TestFalse(TEXT("P closes and restores input"),Pack->IsOpen() || PC->IsMoveInputIgnored() ||
                    PC->IsLookInputIgnored() || PC->bShowMouseCursor);
                Test.TestTrue(TEXT("First catch"),Book->RecordCatch(0));
                Test.TestFalse(TEXT("Duplicate ignored"),Book->RecordCatch(0));
                Book->RecordCatch(4);
                Book->RecordCatch(9);
                Saves.Reload();
                Tap(EKeys::P);
                break;
            case 3:
                Test.TestTrue(TEXT("Partial collection reloaded"),Book->Count()==3 && Book->HasCaught(0) &&
                    Book->HasCaught(4) && Book->HasCaught(9) && !Rod->IsNextLevelUnlocked());
                Photo(TEXT("AlmanacPartial"));
                break;
            case 4:
            {
                if (!Test.TestTrue(TEXT("Ready to click"),Pack->IsAlmanacOpen())) return true;
                const FGeometry G = Focus->GetCachedGeometry();
                const auto Size = G.GetLocalSize();
                const float Scale = FMath::Min(1.5f,(Size/FVector2D(1160,716)).GetMin()*.94f);
                auto Click = [&](FVector2D P) {
                    const auto Pos = G.LocalToAbsolute((P-FVector2D(580,358))*Scale+Size*.5f);
                    const FPointerEvent E(0,Pos,Pos,{EKeys::LeftMouseButton},EKeys::LeftMouseButton,0,FModifierKeysState());
                    Focus->OnMouseButtonDown(G,E);
                    Focus->OnMouseButtonUp(G,E);
                };
                Click({358,234});
                Test.TestTrue(TEXT("Locked click cannot animate"),Pack->IsAlmanacOpen() && !Rod->IsPreviewing());
                Click({136,234});
                Test.TestTrue(TEXT("Caught click plays perch"),!Pack->IsOpen() && Playing(Fish,TEXT("Idle")) &&
                    SpeciesId(Fish)==TEXT("Perch"));
                Tap(EKeys::Right);
                break;
            }
            case 5:
                Test.TestEqual(TEXT("Right skips locked fish"),SpeciesId(Fish),FString(TEXT("Pike")));
                Tap(EKeys::Left);
                break;
            case 6:
                Test.TestEqual(TEXT("Left skips locked fish"),SpeciesId(Fish),FString(TEXT("Perch")));
                Tap(EKeys::P);
                break;
            case 7:
                Test.TestTrue(TEXT("P returns to the list"),Pack->IsAlmanacOpen() && !Rod->IsPreviewing());
                Key(EKeys::Escape);
                for (int32 I=0; I<LakeFish::Count; ++I)
                    if (I!=8) Book->RecordCatch(I);
                Test.TestTrue(TEXT("Nine species are insufficient"),Book->Count()==LakeFish::Count-1 && !Rod->IsNextLevelUnlocked());
                Book->RecordCatch(8);
                Test.TestTrue(TEXT("Final species unlocks next level"),Rod->IsNextLevelUnlocked() && !Book->HasUnsavedChanges());
                Saves.Reload();
                Tap(EKeys::P);
                break;
            case 8:
                Test.TestTrue(TEXT("Unlock survives reload"),Book->Count()==LakeFish::Count && Rod->IsNextLevelUnlocked());
                Photo(TEXT("AlmanacComplete"));
                break;
            case 9:
                Key(EKeys::Right);
                Key(EKeys::Enter);
                Test.TestTrue(TEXT("Keyboard activates selection"),Rod->IsPreviewing() && Playing(Fish,TEXT("Idle")));
                Rod->Stow();
                Pack->Close();
                return true;
            }
            return false;
        }
    };

    class FPreviewFish final : public IAutomationLatentCommand
    {
        FAutomationTestBase& Test;
        TWeakObjectPtr<ALakeWalker> Pawn;
        FTestAlmanac Saves;
        int32 Index = -2;
        float Next = 0;
        int32 InitialCount = 0;
        int32 InitialBait = 0;
        bool PhotoPending = false;
    public:
        FPreviewFish(FAutomationTestBase& InTest, ALakeWalker* P) : Test(InTest),Pawn(P),Saves(P) {}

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
            if (Index==-2)
            {
                InitialCount = Pawn->Backpack->Storage.Catch().Num();
                InitialBait = Pawn->Backpack->Storage.BaitCount();
                for (int32 I=0; I<LakeFish::Count; ++I) Pawn->Fishing->Almanac->RecordCatch(I);
                Tap(EKeys::P);
            }
            else if (Index==-1) Pawn->Fishing->PreviewFish(0);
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
                Test.TestTrue(TEXT("Back to almanac"),Pawn->Backpack->IsAlmanacOpen());
                Pawn->Backpack->Close();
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
        FTestAlmanac Saves;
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
        FTryRod(FAutomationTestBase& InTest, ALakeWalker* P) : Test(InTest),Pawn(P),Saves(P) {}

        virtual bool Update() override
        {
            if (!Test.TestTrue(TEXT("Walker present"),Pawn.IsValid())) return true;
            const float Time = Pawn->GetWorld()->GetTimeSeconds();
            if (Time<Next) return false;
            Next = Time+.43f;
            auto* PC = CastChecked<APlayerController>(Pawn->GetController());
            auto* Rod = Pawn->Fishing;
            auto& Box = Pawn->Backpack->Storage;
            const int32 BaitLeft = Box.BaitCount();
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
                Test.TestEqual(TEXT("Invalid casts cost nothing"),BaitLeft,10);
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
                Rod->ToggleAlmanac();
                Test.TestFalse(TEXT("Line out blocks the almanac"),Pawn->Backpack->IsAlmanacOpen());
                Test.TestTrue(TEXT("No waiting countdown"),Rod->Prompt().IsEmpty());
                Test.TestEqual(TEXT("First submerged cast"),BaitLeft,9);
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
                Test.TestEqual(TEXT("Withdrawal costs one, cancelled swing costs nothing"),BaitLeft,9);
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
                // Prepare six worms, one shrimp and two anchovies for the remaining casts.
                Box.StoreFish(TEXT("Angler"));
                Box.SellAll();
                for (int32 I=0; I<3; ++I) Box.UseBait();
                Test.TestTrue(TEXT("Buy premium bait"),Box.BuyJars(1,EBait::Anchovies) && Box.EquipBait(EBait::Anchovies));
                for (int32 I=0; I<8; ++I) Box.UseBait();
                Test.TestTrue(TEXT("Buy shrimp"),Box.BuyJars(1,EBait::Shrimp) && Box.EquipBait(EBait::Shrimp));
                for (int32 I=0; I<9; ++I) Box.UseBait();
                Tap(EKeys::F);
                Step = 57;
                break;
            case 57:
                Tap(EKeys::Q);
                Step = 21;
                break;
            case 21:
                if (FullContainer)
                {
                    Rod->Stow();
                    Pawn->Backpack->RodLevel = 2;
                    Test.TestTrue(TEXT("Last anchovy available"),Box.EquipBait(EBait::Anchovies));
                    Rod->Toggle();
                }
                else
                {
                    Test.TestTrue(TEXT("Q equips anchovies"),Box.EquippedBait()==EBait::Anchovies && BaitLeft==2);
                    TInlineComponentArray<UStaticMeshComponent*> Parts(Pawn.Get());
                    Test.TestTrue(TEXT("Bait changes the visible hook"),Parts.ContainsByPredicate([](UStaticMeshComponent* Part) {
                        return Part->IsVisible() && GetNameSafe(Part->GetStaticMesh())==TEXT("AnchovyHook");
                    }));
                    Photo(TEXT("AnchovyRod"));
                }
                // First check for the catch, final check for the full-box release.
                Rod->TestRolls = FullContainer ? TArray<int32>{99,99,99,0,99,11} : TArray<int32>{0,99,12};
                Tap(EKeys::LeftMouseButton);
                Next = Time+2.25f;
                break;
            case 22:
            {
                Test.TestEqual(TEXT("Only one anchovy spent"),BaitLeft,FullContainer ? 0 : 1);
                const auto* Fight = Rod->Encounter();
                if (!Test.TestNotNull(TEXT("Waiting for a bite"),Fight)) { Restore(); break; }
                Rod->ChangeBait();
                Test.TestTrue(TEXT("Cast locks the bait even after using the last piece"),
                    Box.EquippedBait()==EBait::Anchovies && Fight->Bait==EBait::Anchovies && Rod->Prompt().IsEmpty());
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
                // Photograph the bite two passes before the strike. A frame
                // capture can itself take longer than the 120 ms target.
                Next = Fight->BiteAt+5.25f*FFishingFight::SweepSeconds;
                break;
            }
            case 24:
                if (!Test.TestNotNull(TEXT("Encounter active"),Rod->Encounter())) { Restore(); break; }
                Test.TestTrue(TEXT("Biting after random wait"),Rod->Encounter()->Phase==FFishingFight::EPhase::Biting);
                Test.TestTrue(TEXT("Bites the hook"),Playing(CatchMesh,TEXT("Bite")));
                if (!FullContainer) Photo(TEXT("Bite"));
                Next = Rod->Encounter()->BiteAt+7.45f*FFishingFight::SweepSeconds;
                break;
            case 25:
                Test.TestTrue(TEXT("Float dives with the green band"),Rod->Prompt().IsEmpty() &&
                    Rod->HookPosition().Z < Bore->WaterPoint().Z-29.f);
                PC->InputKey(EKeys::LeftMouseButton,IE_Pressed,1,false);
                Next = Time+.35f;
                break;
            case 26:
            {
                const auto* Fight = Rod->Encounter();
                if (!Test.TestTrue(TEXT("Hook press reels without repeated clicks"),Fight &&
                    Fight->Phase==FFishingFight::EPhase::Reeling && Fight->Held && Fight->Progress>5))
                    { Restore(); break; }
                Test.TestTrue(TEXT("Struggles on line"),Playing(CatchMesh,TEXT("Struggle")));
                Photo(FullContainer ? TEXT("ReelStartLevel2") : TEXT("ReelStart"));
                Next = Fight->HookedAt+8.f;
                Step = 52;
                break;
            }
            case 52:
                Photo(TEXT("Reeling"));
                Next = Time+1.8f;
                break;
            case 53:
            {
                const auto* Fight = Rod->Encounter();
                if (!Test.TestTrue(TEXT("Full bar waits for a pull"),Fight && Fight->Progress==100 &&
                    Fight->Phase==FFishingFight::EPhase::Pulling && Rod->CapturesMouse()))
                    { Restore(); break; }
                Test.TestTrue(TEXT("No early credit"),Pawn->Backpack->Storage.Catch().Num()==
                    (FullContainer ? int32(FPackStorage::FishCapacity) : InitialPack.Catch().Num()));
                Test.TestEqual(TEXT("No almanac credit before landing"),Rod->Almanac->Count(),0);
                if (FullContainer) PC->InputKey(EKeys::LeftMouseButton,IE_Released,0,false);
                PC->InputAxis(EKeys::MouseX,180.f,.016f,1,false);
                PC->InputAxis(EKeys::MouseY,28.f,.016f,1,false);
                Next = Time+.35f;
                break;
            }
            case 54:
            {
                const auto* Fight = Rod->Encounter();
                if (!Test.TestTrue(TEXT("A short push lifts the rod partway"),Fight &&
                    Fight->PullProgress>0 && Fight->PullProgress<1 && Pawn->Drill->AimedHole()==Bore.Get()))
                    { Restore(); break; }
                Photo(TEXT("PullNow"));
                Next = Time+.25f;
                break;
            }
            case 55:
                PC->InputAxis(EKeys::MouseY,55.f,.016f,1,false);
                Landed = Time;
                Next = Landed+.17f;
                break;
            case 56:
                if (!FullContainer) PC->InputKey(EKeys::LeftMouseButton,IE_Released,0,false);
                if (!Test.TestTrue(TEXT("Forward mouse movement lands fish"),!Rod->Encounter() &&
                    Rod->Prompt().Contains(TEXT("caught an anglerfish"))))
                    { Restore(); break; }
                Test.TestTrue(TEXT("Swipe keeps the hole in view"),Pawn->Drill->AimedHole()==Bore.Get());
                Next = Landed+1.35f;
                Step = 27;
                break;
            case 27:
            {
                Test.TestEqual(TEXT("Reeling costs no extra bait"),BaitLeft,FullContainer ? 0 : 1);
                const auto& Fish = Pawn->Backpack->Storage.Catch();
                Test.TestEqual(TEXT("Same fish from cast to landing"),SpeciesId(CatchMesh),HookSpecies);
                Test.TestTrue(TEXT("Result names catch"),Rod->Prompt().Contains(TEXT("caught an anglerfish")));
                Test.TestTrue(TEXT("Landing earns an entry even on release"),Rod->Almanac->Count()==1 &&
                    Rod->Almanac->HasCaught(LakeFish::Count-1) && Rod->Prompt().Contains(TEXT("New in your almanac")));
                const auto Measured = Rod->Almanac->Record(LakeFish::Count-1);
                Test.TestTrue(TEXT("One measurement even for full-box release"),
                    Measured.Landed==1 && Measured.LongestMM>0 && Measured.HeaviestG>0);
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
                Rod->ChangeBait();
                Test.TestTrue(TEXT("Wrap to worms, other stacks intact"),Box.EquippedBait()==EBait::Worms &&
                    Box.BaitCount()==6 && Box.BaitCount(EBait::Shrimp)==1);
                Rod->TestRolls = {0,0,12};
                Tap(EKeys::LeftMouseButton);
                Next = Time+2.25f;
                break;
            case 30:
                if (!Test.TestNotNull(TEXT("Second encounter"),Rod->Encounter())) { Restore(); break; }
                Next = Rod->Encounter()->CheckAt(1)+FFishingFight::ApproachSeconds+.45f*FFishingFight::SweepSeconds;
                break;
            case 31:
                Tap(EKeys::LeftMouseButton);
                Next = Time+.15f;
                break;
            case 32:
                if (const auto* Fight = Rod->Encounter())
                {
                    Test.TestTrue(TEXT("Tap hooks and releases"),Fight->Phase==FFishingFight::EPhase::Reeling && !Fight->Held);
                    if (Time-Fight->HookedAt<4.f)
                    {
                        Next = Fight->HookedAt+4.1f;
                        --Step;
                        break;
                    }
                    Test.TestEqual(TEXT("Still hooked with one point left"),Fight->Progress,1);
                    Photo(TEXT("ReelLow"));
                    Next = Fight->HookedAt+5.35f;
                }
                else Test.AddError(TEXT("Lost fish before reaching zero"));
                break;
            case 33:
                Test.TestEqual(TEXT("Escape earns no new entry"),Rod->Almanac->Count(),1);
                Test.TestEqual(TEXT("Escaped fish uses one worm"),BaitLeft,5);
                Test.TestFalse(TEXT("Escaped fish hidden"),CatchMesh && CatchMesh->IsVisible());
                Test.TestTrue(TEXT("Leaving button released loses fish"),Rod->Prompt().Contains(TEXT("wiggled free")) &&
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
                Test.TestTrue(TEXT("Eleventh cast blocked with restock hint"),BaitLeft==0 && !Rod->HasLineOut() &&
                    Rod->Prompt().Contains(TEXT("Out of bait")) && Rod->Prompt().Contains(TEXT("red hut")));
                Photo(TEXT("NoBait"));
                break;
            case 36:
                Tap(EKeys::F);
                Tap(EKeys::F);
                Tap(EKeys::LeftMouseButton);
                break;
            case 37:
                Test.TestTrue(TEXT("Re-equipping cannot refill bait"),BaitLeft==0 && Rod->IsEquipped() && !Rod->HasLineOut());
                Test.TestTrue(TEXT("Restock"),Pawn->Backpack->Storage.BuyJars(2));
                Tap(EKeys::LeftMouseButton);
                Step = 45;
                break;
            case 38:
                // Test four misses, a catfish escape and four early withdrawals.
                if (SpareCasts==0) Rod->TestRolls = {99,99,99,99,12};
                else if (SpareCasts==1)
                {
                    Rod->ChangeBait();
                    Test.TestTrue(TEXT("Skip unowned types to shrimp"),Box.EquippedBait()==EBait::Shrimp);
                    Rod->TestRolls = {0,94,12};
                }
                else
                {
                    if (SpareCasts==2)
                    {
                        Rod->ChangeBait();
                        Rod->ChangeBait();
                    }
                    Rod->TestRolls = {12};
                }
                Tap(EKeys::LeftMouseButton);
                Next = Time+2.25f;
                break;
            case 39:
                ++SpareCasts;
                if (!Test.TestTrue(TEXT("Repeat cast submerged"),Rod->IsFishing())) { Restore(); break; }
                Test.TestEqual(TEXT("Repeat cast cost"),BaitLeft,SpareCasts==1 ? 4 : SpareCasts==2 ? 0 : 6-SpareCasts);
                if (SpareCasts==1)
                {
                    Next = Rod->Encounter()->StartedAt+17;
                    break;
                }
                if (SpareCasts==2)
                {
                    Next = Rod->Encounter()->CheckAt(1)+FFishingFight::ApproachSeconds+.45f*FFishingFight::SweepSeconds;
                    Step = 42;
                    break;
                }
                Tap(EKeys::LeftMouseButton);
                Next = Time+1.35f;
                if (SpareCasts==6)
                {
                    Pawn->Backpack->Storage.SellAll();
                    Saves.Reload();
                    Test.TestTrue(TEXT("Sale and reload keep a catch"),Rod->Almanac->Count()==1 &&
                        Rod->Almanac->HasCaught(LakeFish::Count-1));
                    // Give the full-box release a fresh checklist to prove that it counts.
                    UGameplayStatics::DeleteGameInSlot(Saves.Slot,0);
                    Saves.Reload();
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
                    Rod->Prompt().Contains(TEXT("Sneaky fish")) && BaitLeft==4 && !CatchMesh->IsVisible());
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
                Test.TestTrue(TEXT("Heavy fish escapes without a catch"),!Rod->IsFishing() && BaitLeft==0 &&
                    Pawn->Backpack->Storage.Catch().Num()==InitialPack.Catch().Num()+1 &&
                    Rod->Prompt().Contains(TEXT("Catfish got away")) && Rod->Prompt().Contains(TEXT("level 2")) &&
                    !Bore->IsDepleted() && Rod->TestRolls.Num()==0);
                Photo(TEXT("HeavyEscape"));
                Test.TestTrue(TEXT("No silent fallback to other bait"),Rod->Prompt().Contains(TEXT("Press Q")) &&
                    Box.BaitCount(EBait::Worms)==4 && Box.BaitCount(EBait::Anchovies)==1);
                Next = Time+1.2f;
                Step = 38;
                break;
            case 45:
                Test.TestTrue(TEXT("Depleted hole stays closed without charging bait"),
                    !Rod->HasLineOut() && BaitLeft==20 && Rod->Prompt().Contains(TEXT("moved on")));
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
                Test.TestTrue(TEXT("Fishing resumes at the new hole"),Rod->IsFishing() && BaitLeft==19);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFishAlmanacTest,"IceFishing.Fishing.Almanac",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FFishAlmanacTest::RunTest(const FString& Parameters)
{
    auto* Client = GEngine->GameViewport;
    auto* PC = Client && Client->GetWorld() ? Client->GetWorld()->GetFirstPlayerController() : nullptr;
    auto* Player = PC ? Cast<ALakeWalker>(PC->GetPawn()) : nullptr;
    if (!TestNotNull(TEXT("Local walker"),Player)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FAlmanacVisit(*this, Player));
    return true;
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFishingWeatherTest,"IceFishing.Fishing.WeatherOdds",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FFishingWeatherTest::RunTest(const FString& Parameters)
{
    using Input = FFishingFight::EInput;
    constexpr int32 Expected[] = {35,40,50,45,38};
    for (int32 Level = 0; Level < int32(UE_ARRAY_COUNT(Expected)); ++Level)
    {
        int32 Hits = 0;
        int32 Draws = 0;
        for (int32 Roll = 0; Roll < 100; ++Roll)
        {
            FFishingFight Fight;
            Fight.Begin(0,1);
            Fight.Step(5,Input::Tick,[&]() { ++Draws; return Roll; }, Level * .25f);
            if (Fight.SpeciesIndex == INDEX_NONE) continue;
            ++Hits;
            TestEqual(TEXT("Weather leaves the species draw unchanged"), Fight.SpeciesIndex, LakeFish::Draw(Roll,EBait::Worms));
        }
        TestEqual(TEXT("Successful checks per hundred"), Hits, Expected[Level]);
        TestEqual(TEXT("Only hits spend a species roll"), Draws, 100 + Hits);
    }

    TestEqual(TEXT("Flurries halfway to steady snow"), FFishingFight::FishChance(.375f), 45);
    FFishingFight Fight;
    Fight.Begin(0,1);
    auto Roll = []() { return 45; };
    Fight.Step(5,Input::Tick,Roll,.375f);
    TestEqual(TEXT("First check misses at the threshold"), Fight.SpeciesIndex, INDEX_NONE);
    Fight.Step(10,Input::Tick,Roll,.40f);
    TestTrue(TEXT("Next check uses increasing snow on the same cast"),
        Fight.Checks == 2 && Fight.SpeciesIndex == LakeFish::Draw(45,EBait::Worms));
    Fight.Step(15,Input::Tick,Roll,0.f);
    TestTrue(TEXT("Clearing skies keep the bite"), Fight.Phase == FFishingFight::EPhase::Biting && Fight.Checks == 2);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFishingBaitTest,"IceFishing.Fishing.Bait",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FFishingBaitTest::RunTest(const FString& Parameters)
{
    // Columns follow the almanac. Verify all 500 outcomes through the bite logic.
    constexpr int32 Expected[LakeBait::Count][LakeFish::Count] = {
        {39,33,28, 0, 0, 0, 0, 0, 0, 0},
        { 0, 0,61,39, 0, 0, 0, 0, 0, 0},
        {54, 0, 0, 0,23,23, 0, 0, 0, 0},
        {75, 0, 0, 0, 0, 0,13,12, 0, 0},
        { 0, 0, 0, 0,84, 0, 0, 0, 8, 8}
    };
    for (int32 B=0; B<LakeBait::Count; ++B)
    {
        int32 Frequency[LakeFish::Count] = {};
        for (int32 Roll=0; Roll<100; ++Roll)
        {
            FFishingFight Fight;
            Fight.Begin(0,1,EBait(B));
            int32 Rolls = 0;
            Fight.Step(5,FFishingFight::EInput::Tick,[&]() { return Rolls++==0 ? 0 : Roll; });
            if (!TestTrue(TEXT("Draw is valid"),Rolls==2 && Fight.SpeciesIndex>=0 && Fight.SpeciesIndex<LakeFish::Count))
                return false;
            ++Frequency[Fight.SpeciesIndex];
        }
        for (int32 I=0; I<LakeFish::Count; ++I)
        {
            const auto& Entry = LakeFish::Species[I];
            TestEqual(FString::Printf(TEXT("%s with %s"),Entry.Label,LakeBait::Types[B].Label),Frequency[I],Expected[B][I]);
            TestEqual(TEXT("Guide matches draw"),Entry.Takes(EBait(B)),Frequency[I]>0);
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFightTimingTest,"IceFishing.Fishing.Timing",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FFightTimingTest::RunTest(const FString& Parameters)
{
    using Result = FFishingFight::EResult;
    using Phase = FFishingFight::EPhase;
    using Input = FFishingFight::EInput;
    FFishingFight Fight;
    int32 Rolls = 0;
    auto Miss = [&]() { ++Rolls; return 99; };
    auto Hit = []() { return 0; };
    Fight.Begin(10,1);
    for (int32 I=1; I<=4; ++I)
    {
        const float Deadline = 10.f+5.f*I;
        TestTrue(TEXT("No roll before deadline"),Fight.Step(Deadline-.01f,Input::Tick,Miss)==Result::Continue && Rolls==I-1);
        const auto Outcome = Fight.Step(Deadline,Input::Tick,Miss);
        TestTrue(TEXT("One roll per deadline"),Rolls==I && Fight.SpeciesIndex==INDEX_NONE &&
            Outcome==(I==4 ? Result::NoFish : Result::Continue));
        if (I<4) Fight.Step(Deadline,Input::Tick,Miss);
    }
    TestEqual(TEXT("No species draw on empty cast"),Rolls,4);
    Fight.Begin(0,1);
    TestTrue(TEXT("Can withdraw while waiting"),Fight.Step(4.95f,Input::Press,Miss)==Result::Withdraw && Rolls==4);
    Rolls = 0;
    Fight.Begin(0,1);
    auto LastChance = [&]() { return ++Rolls<=3 ? FFishingFight::FishChance(0) : FFishingFight::FishChance(0)-1; };
    TestTrue(TEXT("Delayed tick includes final chance"),Fight.Step(20,Input::Tick,LastChance)==Result::Continue &&
        Fight.Checks==4 && Rolls==5 && Fight.Phase==Phase::Approaching);
    Fight.Step(21.5f,Input::Tick,LastChance);
    TestTrue(TEXT("Final fish can bite after search ends"),Fight.Phase==Phase::Biting && Rolls==5);

    auto StartBite = [&](int32 Level, int32 SpeciesRoll=0, EBait Bait=EBait::Worms)
    {
        Fight.Begin(0,Level,Bait);
        int32 Draws = 0;
        Fight.Step(5,Input::Tick,[&]() { return ++Draws==1 ? 0 : SpeciesRoll; });
        TestTrue(TEXT("Successful roll draws one species"),Draws==2 && Fight.Checks==1 &&
            Fight.SpeciesIndex==LakeFish::Draw(SpeciesRoll,Bait));
    };
    StartBite(1);
    constexpr float Sweep = FFishingFight::SweepSeconds;
    const float FirstCentre = Fight.BiteAt+.5f*Sweep;
    TestTrue(TEXT("Marker covers 70% in 0.6 seconds"),FMath::IsNearlyEqual(Fight.Sweep(Fight.BiteAt+.6f),.7f,.001f));
    // Sample one millisecond either side of the 120 ms click window.
    TestTrue(TEXT("Before green"),Fight.Step(FirstCentre-.061f,Input::Press,Hit)==Result::Early);
    StartBite(1);
    TestTrue(TEXT("Inside top edge"),Fight.Step(FirstCentre-.059f,Input::Press,Hit)==Result::Continue && Fight.Phase==Phase::Reeling);
    StartBite(1);
    TestTrue(TEXT("Inside bottom edge"),Fight.Step(FirstCentre+.059f,Input::Press,Hit)==Result::Continue && Fight.Phase==Phase::Reeling);
    StartBite(1);
    TestTrue(TEXT("After green"),Fight.Step(FirstCentre+.061f,Input::Press,Hit)==Result::Late);
    StartBite(1);
    TestTrue(TEXT("Reverses at bottom"),FMath::IsNearlyEqual(Fight.Sweep(Fight.BiteAt+Sweep),1.f,.001f));
    TestTrue(TEXT("Climbs at same speed"),FMath::IsNearlyEqual(Fight.Sweep(Fight.BiteAt+1.25f*Sweep),.75f,.001f));
    TestTrue(TEXT("Reverses at top"),FMath::IsNearlyZero(Fight.Sweep(Fight.BiteAt+2.f*Sweep),.001f));
    TestTrue(TEXT("Early on return"),Fight.Step(FirstCentre+Sweep-.061f,Input::Press,Hit)==Result::Early);
    StartBite(1);
    TestTrue(TEXT("Late on return"),Fight.Step(FirstCentre+Sweep+.061f,Input::Press,Hit)==Result::Late);
    StartBite(1);
    Rolls = 0;
    for (int32 Pass=0; Pass<12; ++Pass)
    {
        const float Centre = FirstCentre+Sweep*Pass;
        TestTrue(TEXT("Can wait through green"),Fight.Step(Centre,Input::Tick,Miss)==Result::Continue &&
            Fight.Phase==Phase::Biting && Fight.InTarget(Fight.Sweep(Centre)));
        FFishingFight Strike = Fight;
        TestTrue(TEXT("Each crossing can hook the fish"),Strike.Step(Centre,Input::Press,Miss)==Result::Continue &&
            Strike.Phase==Phase::Reeling && Strike.Progress==5);
    }
    TestTrue(TEXT("Same fish until timeout"),Fight.Step(Fight.BiteAt+9.99f,Input::Tick,Miss)==Result::Continue &&
        Fight.Phase==Phase::Biting && Fight.Checks==1 && Rolls==0);
    TestTrue(TEXT("Ten seconds without a click loses fish"),Fight.Step(Fight.BiteAt+10.f,Input::Tick,Miss)==Result::Missed);
    TestTrue(TEXT("No strike after timeout"),Fight.Step(Fight.BiteAt+10.5f,Input::Press,Miss)==Result::Missed);

    StartBite(1);
    const float T = FirstCentre;
    TestTrue(TEXT("Hook press starts winding at 5%"),Fight.Step(T,Input::Press,Hit)==Result::Continue &&
        Fight.Phase==Phase::Reeling && Fight.Held && Fight.Progress==5);
    TestTrue(TEXT("Early swipe cannot land a fish"),Fight.Pull(T+.05f,20)==Result::Continue && Fight.PullProgress==0);
    Fight.Step(T+.099f,Input::Tick,Hit);
    TestEqual(TEXT("No partial point"),Fight.Progress,5);
    Fight.Step(T+.1f,Input::Tick,Hit);
    TestEqual(TEXT("First point at 100 ms"),Fight.Progress,6);
    Fight.Step(T+1.f,Input::Release,Hit);
    TestTrue(TEXT("Release settles a delayed frame"),!Fight.Held && Fight.Progress==15);
    Fight.Step(T+1.99f,Input::Tick,Hit);
    TestEqual(TEXT("No early drain"),Fight.Progress,15);
    Fight.Step(T+2.f,Input::Tick,Hit);
    TestEqual(TEXT("One point per released second"),Fight.Progress,14);
    Fight.Step(T+4.1f,Input::Press,Hit);
    TestTrue(TEXT("Resume without a click bonus"),Fight.Held && Fight.Progress==12);
    Fight.Step(T+4.31f,Input::Tick,Hit);
    TestEqual(TEXT("Holding resumes fill"),Fight.Progress,14);
    Fight.Step(T+4.32f,Input::Release,Hit);
    TestTrue(TEXT("Press cannot rescue zero"),Fight.Step(T+18.33f,Input::Press,Hit)==Result::TooSlow && Fight.Progress==0);

    for (int32 I=0; I<LakeFish::Count; ++I)
    {
        const auto& Entry = LakeFish::Species[I];
        int32 B=0, SpeciesRoll=0;
        while (B<LakeBait::Count && !Entry.Takes(EBait(B))) ++B;
        if (!TestTrue(TEXT("Every fish has a bait"),B<LakeBait::Count)) return false;
        while (SpeciesRoll<100 && LakeFish::Draw(SpeciesRoll,EBait(B))!=I) ++SpeciesRoll;
        if (!TestTrue(TEXT("Every species reachable"),SpeciesRoll<100)) return false;
        for (int32 Level : {1,2})
        {
            StartBite(Level,SpeciesRoll,EBait(B));
            Fight.Step(T,Input::Press,Hit);
            if (Level<Entry.MinRodLevel)
            {
                TestTrue(Entry.Label,Fight.Phase==Phase::BreakingFree);
                TestTrue(TEXT("Holding cannot save an overloaded rod"),Fight.Step(T+1.7f,Input::Tick,Hit)==Result::TooHeavy);
                continue;
            }
            TestTrue(Entry.Label,Fight.Phase==Phase::Reeling && Fight.Progress==5 && Fight.Held);
            const bool Big = Entry.MinRodLevel>1;
            const float Interval = Big ? .35f : .1f;
            const float Full = T+(Big ? 33.25f : 9.5f);
            Fight.Step(T+Interval-.001f,Input::Tick,Hit);
            TestEqual(TEXT("Wait for a complete point"),Fight.Progress,5);
            Fight.Step(T+Interval,Input::Tick,Hit);
            TestEqual(TEXT("Species determines reel speed"),Fight.Progress,6);
            Fight.Step(Full-.001f,Input::Tick,Hit);
            TestTrue(TEXT("Still winding"),Fight.Phase==Phase::Reeling && Fight.Progress==99);
            FFishingFight Delayed = Fight;
            TestTrue(TEXT("A stalled frame cannot extend the pull"),Delayed.Step(Full+3.1f,Input::Tick,Hit)==Result::MissedPull);
            TestTrue(TEXT("Full bar waits for the mouse"),Fight.Step(Full,Input::Tick,Hit)==Result::Continue &&
                Fight.Phase==Phase::Pulling && Fight.Progress==100 && Fight.PullProgress==0);
            FFishingFight Idle = Fight;
            TestTrue(TEXT("No gesture loses the fish"),Idle.Step(Full+3.f,Input::Tick,Hit)==Result::MissedPull);
            TestTrue(TEXT("Late swipe fails"),Idle.Pull(Full+3.f,10)==Result::MissedPull);
            Fight.Step(Full+.1f,Input::Release,Hit);
            TestTrue(TEXT("Reverse motion does not count"),Fight.Pull(Full+.2f,-10)==Result::Continue && Fight.PullProgress==0);
            TestTrue(TEXT("Small movement is not enough"),Fight.Pull(Full+.3f,2)==Result::Continue);
            TestTrue(TEXT("Complete swipe before deadline"),Fight.Pull(Full+2.99f,3.1f)==Result::Caught);
        }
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
