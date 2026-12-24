#include "LakeMeshLibrary.h"
#include "AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpression.h"
#include "PhysicsEngine/BodySetup.h"
#include "RawMesh.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, LakeEditor)

void ULakeMeshLibrary::SetVertexOffset(UMaterial* Material, UMaterialExpression* Expression)
{
    if (Material && Expression && Expression->GetOuter() == Material)
        Material->WorldPositionOffset.Connect(0, Expression);
}

AActor* ULakeMeshLibrary::PlaceLakeActor(UWorld* World, TSubclassOf<AActor> ActorType, FVector Location, FRotator Rotation)
{
    FActorSpawnParameters Options;
    Options.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    return World->SpawnActor<AActor>(ActorType, Location, Rotation, Options);
}

UStaticMesh* ULakeMeshLibrary::BuildLakeMesh(const FString& Name, UMaterialInterface* Material, bool Collision)
{
    const FString File = FPaths::ProjectSavedDir() / TEXT("Winter") / (Name + TEXT(".mesh"));
    TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*File));
    if (!Reader || !Material) return nullptr;

    int32 Vertices, Triangles;
    *Reader << Vertices << Triangles;
    if (Vertices <= 0 || Triangles <= 0 || Reader->TotalSize() != 8 + 24LL*Vertices + 16LL*Triangles)
        return nullptr;

    FRawMesh Raw;
    TArray<FColor> Colors;
    TArray<FVector2D> Coordinates;
    for (int32 I = 0; I < Vertices; I++)
    {
        FVector V;
        FVector2D UV;
        FColor Color;
        *Reader << V << UV << Color.R << Color.G << Color.B << Color.A;
        Raw.VertexPositions.Add(V * 100.f);
        Colors.Add(Color);
        Coordinates.Add(UV);
    }
    for (int32 I = 0; I < Triangles; I++)
    {
        uint32 A, B, C, Smoothing;
        *Reader << A << B << C << Smoothing;
        for (uint32 Id : {A, C, B})
        {
            if (Id >= uint32(Vertices)) return nullptr;
            Raw.WedgeIndices.Add(Id);
            Raw.WedgeColors.Add(Colors[Id]);
            Raw.WedgeTexCoords[0].Add(Coordinates[Id]);
        }
        Raw.FaceMaterialIndices.Add(0);
        Raw.FaceSmoothingMasks.Add(Smoothing);
    }
    if (Reader->IsError() || !Raw.IsValid()) return nullptr;

    const FString Path = TEXT("/Game/Winter/") + Name;
    UPackage* Package = CreatePackage(*Path);
    Package->FullyLoad();
    UStaticMesh* Mesh = NewObject<UStaticMesh>(Package, *Name, RF_Public | RF_Standalone);
    Mesh->InitResources();
    Mesh->SetLightingGuid();
    auto& Source = Mesh->AddSourceModel();
    Source.BuildSettings.bRecomputeNormals = true;
    Source.BuildSettings.bRecomputeTangents = true;
    Source.BuildSettings.bGenerateLightmapUVs = false;
    Source.BuildSettings.bUseFullPrecisionUVs = true;
    Source.SaveRawMesh(Raw);
    Mesh->GetStaticMaterials().Add(FStaticMaterial(Material));
    Mesh->Build(false);
    Mesh->CreateBodySetup();
    Mesh->GetBodySetup()->CollisionTraceFlag = Collision ? CTF_UseComplexAsSimple : CTF_UseSimpleAsComplex;
    Mesh->PostEditChange();
    FAssetRegistryModule::AssetCreated(Mesh);
    Mesh->MarkPackageDirty();
    return Mesh;
}
