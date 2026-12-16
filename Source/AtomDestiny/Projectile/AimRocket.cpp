#include "AimRocket.h"

#include "AtomDestiny/Unit/UnitState.h"

AAimRocket::AAimRocket(const FObjectInitializer& objectInitializer):
    ARocketBase(objectInitializer)
{
}

void AAimRocket::Tick(float deltaSeconds)
{
    Super::Tick(deltaSeconds);

    if (m_locked)
    {
        const FVector actorPosition = GetActorLocation();
        const FVector targetVector = m_parameters.target.IsValid() ? m_parameters.target->GetActorLocation() - actorPosition : m_points.targetPosition - actorPosition;
        const FQuat targetRotation = targetVector.ToOrientationQuat();

        SetActorRotation(FMath::QInterpConstantTo(GetActorQuat(), targetRotation, deltaSeconds, m_angularSpeed));
    }

    SetActorLocation(GetActorLocation() + GetActorForwardVector() * m_speed * deltaSeconds);
    UpdateTrace();
}

void AAimRocket::Launch()
{
    Super::Launch();

    check(m_parameters.target != nullptr);

    m_points.targetPosition = m_parameters.target->FindComponentByClass<UUnitState>()->GetGroundPoint<FVector>();

    SetOwner(nullptr);

    RunCoroutine(LockOn());
}
