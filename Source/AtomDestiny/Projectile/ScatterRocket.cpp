#include "ScatterRocket.h"

#include "AtomDestiny/Unit/UnitState.h"

AScatterRocket::AScatterRocket(const FObjectInitializer& objectInitializer):
    ARocketBase(objectInitializer)
{
}

void AScatterRocket::Launch()
{
    Super::Launch();

    const FVector2D offset = FMath::RandPointInCircle(m_scatter);

    m_points.targetPosition = m_parameters.target->FindComponentByClass<UUnitState>()->GetGroundPoint<FVector>();
    m_points.targetPosition += FVector{ offset.X, offset.Y, 0.0 };

    m_parameters.target.Reset();    // rocket would be moving to target point instead of target

    RunCoroutine(LockOn());
}
