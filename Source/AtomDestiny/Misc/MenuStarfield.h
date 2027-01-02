#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "MenuStarfield.generated.h"

class UInstancedStaticMeshComponent;

/**
 * Main menu background stars slowly flying toward the camera (the star particle flow of the Unity version).
 * Stars are instances of a small plane, spawned in a box and moved along -X of the actor.
 * Star material reads the color and alpha from per instance custom data 0..3 (RGBA).
 */
UCLASS()
class ATOMDESTINY_API AMenuStarfield : public AActor
{
    GENERATED_BODY()

public:
    AMenuStarfield();

    virtual void Tick(float deltaTime) override;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TObjectPtr<UInstancedStaticMeshComponent> m_stars;

    UPROPERTY(EditAnywhere, meta = (DisplayName = "Star count", ClampMin = "1"))
    int32 m_starCount = 400;

    // Half size of the spawn box in actor space
    UPROPERTY(EditAnywhere, meta = (DisplayName = "Spawn box extent"))
    FVector m_spawnExtent = FVector(1700.f, 10800.f, 5000.f);

    UPROPERTY(EditAnywhere, meta = (DisplayName = "Speed (cm/s)", ClampMin = "0"))
    float m_speed = 1000.f;

    UPROPERTY(EditAnywhere, meta = (DisplayName = "Lifetime (s)", ClampMin = "0.1"))
    float m_lifetime = 40.f;

    // Stars behind this local X (passed the camera) are respawned
    UPROPERTY(EditAnywhere, meta = (DisplayName = "Despawn local X"))
    float m_despawnLocalX = -17000.f;

    UPROPERTY(EditAnywhere, meta = (DisplayName = "Star size (cm)", ClampMin = "1"))
    float m_starSize = 70.f;

    // Each star gets a random color between these two
    UPROPERTY(EditAnywhere, meta = (DisplayName = "Color A"))
    FLinearColor m_colorA = FLinearColor(1.f, 0.55f, 0.85f, 1.f);

    UPROPERTY(EditAnywhere, meta = (DisplayName = "Color B"))
    FLinearColor m_colorB = FLinearColor(0.55f, 1.f, 1.f, 1.f);

    UPROPERTY(EditAnywhere, meta = (DisplayName = "End alpha", ClampMin = "0", ClampMax = "1"))
    float m_endAlpha = 0.11f;

private:
    struct FStar
    {
        FVector location = FVector::ZeroVector;
        FLinearColor color = FLinearColor::White;
        float age = 0.f;
    };

    void RespawnStar(FStar& star, float age) const;
    void UpdateInstances();

    TArray<FStar> m_starData;
    TArray<FTransform> m_transforms;
};
