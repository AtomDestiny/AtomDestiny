#pragma once

#include <Runtime/Core/Public/Math/MathFwd.h>

#include "ProjectilePoints.generated.h"

USTRUCT()
struct FProjectilePoints
{
    GENERATED_BODY()

    FVector spawnPosition;              // start position where projectile was spawned
    FVector targetPosition;             // position of the target (enemy) when projectile was spawned
    FVector raycastHitPosition;         // position of the raycast hit when projectile was spawned
    FVector normal;                     // normal direction of the projectile when it was spawned
    TOptional<FVector> impactPosition;  // set by the projectile itself in NotifyActorBeginOverlap (only for projectiles that support it)
};
