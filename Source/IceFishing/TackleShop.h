#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TackleShop.generated.h"

class ALakeWalker;
class UStaticMeshComponent;

// A separate interior in the lake world keeps the pawn, catch and holes intact.
UCLASS()
class ICEFISHING_API ATackleShop : public AActor
{
    GENERATED_BODY()
public:
    ATackleShop();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    FString Prompt(const ALakeWalker* Player) const;
    bool Interact(ALakeWalker* Player);
    bool IsInside() const { return Inside; }

private:
    enum class ETarget { None, Door, Maya, Exit };
    ETarget Target(const ALakeWalker* Player) const;
    UPROPERTY()
    UStaticMeshComponent* Room;
    UPROPERTY()
    UStaticMeshComponent* Head;
    UPROPERTY()
    UStaticMesh* Sign;
    FTransform Hut;
    FVector ReturnPoint;
    FRotator ReturnView;
    bool HasHut = false;
    bool Inside = false;
    TWeakObjectPtr<ALakeWalker> Visitor;
};
