#include "LakeGameMode.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "SceneManagement.h"
#include "StaticMeshResources.h"
#include "UnrealClient.h"

namespace
{
    class FShoreWalk final : public IAutomationLatentCommand
    {
        FAutomationTestBase& Test;
        TWeakObjectPtr<ALakeWalker> Pawn;
        int32 Step = 0;
        float Started = 0;
        float Next = 0;

        void Screenshot(const FString& Name)
        {
            if (FParse::Param(FCommandLine::Get(), TEXT("LakePhotos")))
            {
                FScreenshotRequest::RequestScreenshot(Name + TEXT(".png"), false, false);
            }
        }

        FString Ground(ALakeWalker* Player)
        {
            FHitResult Hit;
            FVector P = Player->GetActorLocation();
            Player->GetWorld()->LineTraceSingleByChannel(Hit, P, P-FVector(0,0,180), ECC_Visibility,
                FCollisionQueryParams(NAME_None, false, Player));
            auto* Surface = Cast<UStaticMeshComponent>(Hit.GetComponent());
            return Surface ? GetNameSafe(Surface->GetStaticMesh()) : TEXT("No floor");
        }

    public:
        FShoreWalk(FAutomationTestBase& InTest, ALakeWalker* InPawn) : Test(InTest), Pawn(InPawn) {}

        virtual bool Update() override
        {
            auto* Player = Pawn.Get();
            if (!Player)
            {
                Test.AddError(TEXT("Lost player during shore walk"));
                return true;
            }
            UWorld* World = Player->GetWorld();
            const float Time = World->GetTimeSeconds();
            if (!Step)
            {
                Started = Time;
                Next = Time + 2;
                Step++;
            }
            if (Time-Started > 35)
            {
                Test.AddError(FString::Printf(TEXT("Walk blocked at %s"), *Player->GetActorLocation().ToString()));
                return true;
            }
            if (Time < Next) return false;
            const FVector P = Player->GetActorLocation();
            if (Step == 1)
            {
                Test.TestEqual(TEXT("Spawn on snow"), Ground(Player), FString(TEXT("Snowbank")));
                Test.TestTrue(TEXT("Grounded"), Player->GetCharacterMovement()->IsMovingOnGround());
                for (auto Direction : {FVector::ForwardVector, FVector::RightVector, -FVector::ForwardVector, -FVector::RightVector})
                {
                    FHitResult Hit;
                    const FVector Origin(0,0,3300);
                    World->LineTraceSingleByChannel(Hit,Origin,Origin+Direction*13000,ECC_Pawn);
                    Test.TestTrue(TEXT("Boundary at 125 m"), Hit.bBlockingHit && FMath::IsNearlyEqual(Hit.Distance,12500.f,1.f));
                }
                Screenshot(TEXT("Shore"));
                Step++;
                Next = Time+.4f;
            }
            else if (Step == 2 && P.X < -9250)
            {
                Player->AddMovementInput(FVector::ForwardVector);
            }
            else if (Step == 2)
            {
                Test.TestEqual(TEXT("Reached ice"), Ground(Player), FString(TEXT("LakeIce")));
                Player->GetController()->SetControlRotation(FRotator(-11,180,0));
                Step++;
                Next = Time+1;
            }
            else if (Step == 3)
            {
                Screenshot(TEXT("Return"));
                Step++;
                Next = Time+.4f;
            }
            else if (Step == 4 && P.X > -11250)
            {
                Player->AddMovementInput(-FVector::ForwardVector);
            }
            else if (Step == 4)
            {
                Test.TestEqual(TEXT("Returned to snow"), Ground(Player), FString(TEXT("Snowbank")));
                if (!FParse::Param(FCommandLine::Get(), TEXT("LakePhotos"))) return true;
                Player->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
                Player->SetActorLocation(FVector(-15100,-7000,14000));
                Player->GetController()->SetControlRotation(FRotator(-42,25,0));
                Next = Time+1.5f;
                Step++;
            }
            else if (Step == 5)
            {
                Screenshot(TEXT("Overview"));
                Step++;
                Next = Time+1;
            }
            else return true;
            return false;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FForestLODTest,"IceFishing.Lake.ForestLODs",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FForestLODTest::RunTest(const FString& Parameters)
{
    UGameViewportClient* Client = GEngine->GameViewport;
    if (!Client || !Client->Viewport || !Client->GetWorld())
    {
        AddError(TEXT("Run in WinterLake with -game and a rendered viewport"));
        return false;
    }
    UWorld* World = Client->GetWorld();
    ULocalPlayer* Local = GEngine->GetFirstGamePlayer(World);
    if (!TestNotNull(TEXT("Local player"), Local)) return false;
    FSceneViewFamilyContext Family(FSceneViewFamily::ConstructionValues(
        Client->Viewport, World->Scene, Client->EngineShowFlags));
    FVector Eye;
    FRotator Rotation;
    FSceneView* View = Local->CalcSceneView(&Family, Eye, Rotation, Client->Viewport);
    if (!TestNotNull(TEXT("Player view"), View)) return false;

    TSet<UStaticMesh*> Checked;
    int32 Full = 0, Selected = 0;
    int32 Count[4] = {};
    for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
    {
        const auto* Component = It->GetStaticMeshComponent();
        UStaticMesh* Mesh = Component->GetStaticMesh();
        if (!Mesh) continue;
        const bool Tree = Mesh->GetName().StartsWith(TEXT("Spruce"));
        if (!Tree && !Mesh->GetName().StartsWith(TEXT("Stone"))) continue;
        const auto* Data = Mesh->GetRenderData();
        if (!Data || !TestEqual(Mesh->GetName(), Data->LODResources.Num(), Tree ? 4 : 3))
            return false;
        if (!Checked.Contains(Mesh))
        {
            Checked.Add(Mesh);
            FString Counts;
            int32 Previous = MAX_int32;
            for (const auto& Lod : Data->LODResources)
            {
                const int32 Faces = Lod.GetNumTriangles();
                TestTrue(Mesh->GetName() + TEXT(" triangle reduction"), Faces > 0 && Faces < Previous);
                Counts += FString::Printf(TEXT(" %d"), Faces);
                Previous = Faces;
            }
            AddInfo(Mesh->GetName() + Counts);
        }
        // Estimate geometry before occlusion, shadow passes and temporal blending.
        const auto& B = Component->Bounds;
        if (!View->ViewFrustum.IntersectBox(B.Origin, B.BoxExtent)) continue;
        const int32 Index = ComputeStaticMeshLOD(Data, B.Origin, B.SphereRadius, *View, 0);
        if (!Data->LODResources.IsValidIndex(Index)) return false;
        Count[Index]++;
        Full += Data->LODResources[0].GetNumTriangles();
        Selected += Data->LODResources[Index].GetNumTriangles();
    }
    AddInfo(FString::Printf(TEXT("Forest in view: LOD0=%d LOD1=%d LOD2=%d LOD3=%d. Triangles %d -> %d"),
        Count[0], Count[1], Count[2], Count[3], Full, Selected));
    TestEqual(TEXT("All forest meshes present"), Checked.Num(), 9);
    TestTrue(TEXT("Near detail and distant simplification"), Count[0] > 0 && Count[3] > 0 && Selected < Full);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLakeTest,"IceFishing.Lake.RoundTrip",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FLakeTest::RunTest(const FString& Parameters)
{
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        if (Context.WorldType != EWorldType::Game) continue;
        auto* PC = Context.World()->GetFirstPlayerController();
        auto* Player = PC ? Cast<ALakeWalker>(PC->GetPawn()) : nullptr;
        if (!TestNotNull(TEXT("First-person player"), Player)) return false;
        ADD_LATENT_AUTOMATION_COMMAND(FShoreWalk(*this, Player));
        return true;
    }
    AddError(TEXT("Run in WinterLake with -game"));
    return false;
}
#endif
