#include "MenuShipMovementComponent.h"

#include <GameFramework/Actor.h>

UMenuShipMovementComponent::UMenuShipMovementComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UMenuShipMovementComponent::TickComponent(const float deltaTime, const ELevelTick tickType, FActorComponentTickFunction* thisTickFunction)
{
    Super::TickComponent(deltaTime, tickType, thisTickFunction);

    AActor* owner = GetOwner();
    if (owner == nullptr)
        return;

    const FVector location = owner->GetActorLocation();
    const FVector forward = owner->GetActorRotation().Vector();
    const FVector toDestination = (m_destination - location).GetSafeNormal();

    // Turn the nose toward the destination, not faster than the angular speed
    FVector newForward = forward;
    if (!toDestination.IsNearlyZero())
    {
        const float angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(forward, toDestination), -1.f, 1.f));
        const float maxStep = m_angularSpeed * deltaTime;

        if (angle > UE_KINDA_SMALL_NUMBER)
        {
            const FQuat fullTurn = FQuat::FindBetweenNormals(forward, toDestination);
            newForward = FQuat::Slerp(FQuat::Identity, fullTurn, FMath::Min(1.f, maxStep / angle)).RotateVector(forward).GetSafeNormal();
        }
    }

    // Bank into the turn: right wing down when the destination is on the right
    const FVector right = owner->GetActorRightVector();
    const float turnSignal = FVector::DotProduct(toDestination, right);
    const float targetBank = FMath::Abs(turnSignal) < 0.01f ? 0.f : m_maxBank * FMath::Sign(turnSignal);
    m_bank = FMath::FInterpConstantTo(m_bank, targetBank, deltaTime, m_bankSpeed);

    FRotator rotation = newForward.Rotation();
    rotation.Roll = m_bank;

    owner->SetActorLocationAndRotation(location + newForward * m_speed * deltaTime, rotation);
}
