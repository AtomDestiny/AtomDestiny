#include "AimRocket.h"

#include "AtomDestiny/Unit/UnitState.h"

AAimRocket::AAimRocket(const FObjectInitializer& objectInitializer):
    ARocketBase(objectInitializer)
{
}

void AAimRocket::Launch()
{
    Super::Launch();

    m_points.targetPosition = m_parameters.target->FindComponentByClass<UUnitState>()->GetGroundPoint<FVector>();

    RunCoroutine(LockOn());
}
