#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LakeMeshLibrary.generated.h"

UCLASS()
class LAKEEDITOR_API ULakeMeshLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Winter")
    static AActor* PlaceLakeActor(UWorld* World, TSubclassOf<AActor> ActorType, FVector Location, FRotator Rotation);

    // Read geometry produced by Tools/geometry.py. Only used while authoring the map.
    UFUNCTION(BlueprintCallable, Category="Winter")
    static UStaticMesh* BuildLakeMesh(const FString& Name, UMaterialInterface* Material, bool Collision);

    // UE4 hides MP_WorldPositionOffset from MaterialEditingLibrary in Python.
    UFUNCTION(BlueprintCallable, Category="Winter")
    static void SetVertexOffset(UMaterial* Material, class UMaterialExpression* Expression);
};
