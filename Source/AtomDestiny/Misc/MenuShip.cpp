#include "MenuShip.h"

#include "MenuShipMovementComponent.h"

#include <Camera/PlayerCameraManager.h>
#include <Components/StaticMeshComponent.h>
#include <Engine/World.h>
#include <GameFramework/PlayerController.h>
#include <ProceduralMeshComponent.h>

AMenuShip::AMenuShip()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostUpdateWork;

    m_root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = m_root;

    m_mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    m_mesh->SetupAttachment(m_root);
    m_mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    m_mesh->SetCanEverAffectNavigation(false);

    // Trail vertices are in world space, so the component must not follow the ship
    m_trailMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Trail"));
    m_trailMesh->SetupAttachment(m_root);
    m_trailMesh->SetUsingAbsoluteLocation(true);
    m_trailMesh->SetUsingAbsoluteRotation(true);
    m_trailMesh->SetUsingAbsoluteScale(true);
    m_trailMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    m_trailMesh->SetCanEverAffectNavigation(false);
    m_trailMesh->CastShadow = false;

    m_movement = CreateDefaultSubobject<UMenuShipMovementComponent>(TEXT("Movement"));

    m_trailOrigins.Add(FVector::ZeroVector);
}

void AMenuShip::BeginPlay()
{
    Super::BeginPlay();

    m_trailMesh->SetWorldLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
    m_trails.SetNum(m_trailOrigins.Num());
}

void AMenuShip::Tick(const float deltaTime)
{
    Super::Tick(deltaTime);

    m_time += deltaTime;

    const FTransform& transform = GetActorTransform();
    for (int32 index = 0; index < m_trails.Num(); ++index)
    {
        TArray<FTrailPoint>& trail = m_trails[index];
        trail.Add({ transform.TransformPosition(m_trailOrigins[index]), m_time });

        // Drop points older than the trail time
        const int32 firstAlive = trail.IndexOfByPredicate([this](const FTrailPoint& point) { return m_time - point.time <= m_trailTime; });
        if (firstAlive > 0)
            trail.RemoveAt(0, firstAlive);
    }

    UpdateTrails();
}

void AMenuShip::UpdateTrails()
{
    const APlayerController* playerController = GetWorld() != nullptr ? GetWorld()->GetFirstPlayerController() : nullptr;
    if (playerController == nullptr || playerController->PlayerCameraManager == nullptr)
        return;

    const FVector cameraLocation = playerController->PlayerCameraManager->GetCameraLocation();

    TArray<FVector> vertices;
    TArray<int32> triangles;
    TArray<FLinearColor> colors;

    for (const TArray<FTrailPoint>& trail : m_trails)
    {
        if (trail.Num() < 2)
            continue;

        const int32 firstVertex = vertices.Num();

        for (int32 index = 0; index < trail.Num(); ++index)
        {
            const FVector& location = trail[index].location;
            const FVector along = trail[FMath::Min(index + 1, trail.Num() - 1)].location - trail[FMath::Max(index - 1, 0)].location;

            // Strip faces the camera
            const FVector side = FVector::CrossProduct(along, cameraLocation - location).GetSafeNormal() * (m_trailWidth * 0.5f);

            FLinearColor color = m_trailColor;
            color.A = 1.f - FMath::Clamp((m_time - trail[index].time) / m_trailTime, 0.f, 1.f);

            vertices.Add(location - side);
            vertices.Add(location + side);
            colors.Add(color);
            colors.Add(color);

            if (index > 0)
            {
                const int32 v = firstVertex + index * 2;
                triangles.Append({ v - 2, v - 1, v, v - 1, v + 1, v });
            }
        }
    }

    m_trailMesh->CreateMeshSection_LinearColor(0, vertices, triangles, {}, {}, colors, {}, false);

    if (m_trailMaterial != nullptr)
        m_trailMesh->SetMaterial(0, m_trailMaterial);
}
