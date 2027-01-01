#include "MenuStarfield.h"

#include <Components/InstancedStaticMeshComponent.h>
#include <Engine/StaticMesh.h>
#include <UObject/ConstructorHelpers.h>

AMenuStarfield::AMenuStarfield()
{
    PrimaryActorTick.bCanEverTick = true;

    m_stars = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Stars"));
    m_stars->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    m_stars->SetCanEverAffectNavigation(false);
    m_stars->CastShadow = false;
    m_stars->NumCustomDataFloats = 4;
    RootComponent = m_stars;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> planeMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
    if (planeMesh.Succeeded())
        m_stars->SetStaticMesh(planeMesh.Object);
}

void AMenuStarfield::BeginPlay()
{
    Super::BeginPlay();

    m_stars->ClearInstances();
    m_starData.SetNum(m_starCount);
    m_transforms.SetNum(m_starCount);

    // Prewarm: stars are already spread along the whole flight
    for (FStar& star : m_starData)
    {
        RespawnStar(star, FMath::FRandRange(0.f, m_lifetime));
        star.location.X -= m_speed * star.age;
    }

    const FVector scale(m_starSize / 100.f);
    for (int32 index = 0; index < m_starCount; ++index)
    {
        // Plane faces the camera which looks along +X
        m_transforms[index] = FTransform(FRotator(90.f, 0.f, 0.f), m_starData[index].location, scale);
    }

    m_stars->AddInstances(m_transforms, false);
    UpdateInstances();
}

void AMenuStarfield::Tick(const float deltaTime)
{
    Super::Tick(deltaTime);

    for (FStar& star : m_starData)
    {
        star.age += deltaTime;
        star.location.X -= m_speed * deltaTime;

        if (star.age >= m_lifetime || star.location.X < m_despawnLocalX)
            RespawnStar(star, 0.f);
    }

    UpdateInstances();
}

void AMenuStarfield::RespawnStar(FStar& star, const float age) const
{
    star.location = FVector(
        FMath::FRandRange(-m_spawnExtent.X, m_spawnExtent.X),
        FMath::FRandRange(-m_spawnExtent.Y, m_spawnExtent.Y),
        FMath::FRandRange(-m_spawnExtent.Z, m_spawnExtent.Z));

    star.color = FLinearColor::LerpUsingHSV(m_colorA, m_colorB, FMath::FRand());
    star.age = age;
}

void AMenuStarfield::UpdateInstances()
{
    if (m_starData.Num() != m_stars->GetInstanceCount())
        return;

    for (int32 index = 0; index < m_starData.Num(); ++index)
    {
        const FStar& star = m_starData[index];
        m_transforms[index].SetLocation(star.location);

        const float alpha = FMath::Lerp(1.f, m_endAlpha, FMath::Clamp(star.age / m_lifetime, 0.f, 1.f));
        const float customData[4] = { star.color.R, star.color.G, star.color.B, alpha };
        m_stars->SetCustomData(index, MakeArrayView(customData), false);
    }

    m_stars->BatchUpdateInstancesTransforms(0, m_transforms, false, true, true);
}
