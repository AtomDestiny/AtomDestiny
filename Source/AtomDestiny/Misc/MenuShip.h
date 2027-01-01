#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "MenuShip.generated.h"

class UMaterialInterface;
class UMenuShipMovementComponent;
class UProceduralMeshComponent;
class UStaticMeshComponent;

/**
 * Decorative ship flying on the main menu background with white engine trails (TrailRenderer of the Unity version).
 * Mesh, trail points and flight parameters are set on the level instance.
 */
UCLASS()
class ATOMDESTINY_API AMenuShip : public AActor
{
    GENERATED_BODY()

public:
    AMenuShip();

    virtual void Tick(float deltaTime) override;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TObjectPtr<USceneComponent> m_root;

    // Rotate the mesh on the instance so its nose looks along +X of the actor
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TObjectPtr<UStaticMeshComponent> m_mesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TObjectPtr<UProceduralMeshComponent> m_trailMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TObjectPtr<UMenuShipMovementComponent> m_movement;

    // Trail origins in actor space (engines or wing tips)
    UPROPERTY(EditAnywhere, meta = (DisplayName = "Trail origins"))
    TArray<FVector> m_trailOrigins;

    UPROPERTY(EditAnywhere, meta = (DisplayName = "Trail material"))
    TObjectPtr<UMaterialInterface> m_trailMaterial;

    UPROPERTY(EditAnywhere, meta = (DisplayName = "Trail time (s)", ClampMin = "0.05"))
    float m_trailTime = 1.f;

    UPROPERTY(EditAnywhere, meta = (DisplayName = "Trail width (cm)", ClampMin = "0.1"))
    float m_trailWidth = 10.f;

    UPROPERTY(EditAnywhere, meta = (DisplayName = "Trail color"))
    FLinearColor m_trailColor = FLinearColor::White;

private:
    struct FTrailPoint
    {
        FVector location = FVector::ZeroVector;
        float time = 0.f;
    };

    void UpdateTrails();

    // One history per trail origin, the newest point is the last one
    TArray<TArray<FTrailPoint>> m_trails;
    float m_time = 0.f;
};
