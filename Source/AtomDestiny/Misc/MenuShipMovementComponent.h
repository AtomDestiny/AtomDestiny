#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "MenuShipMovementComponent.generated.h"

/**
 * Main menu background flight: the owner turns toward the destination point with limited angular speed,
 * banks into the turn and keeps flying forward, so it circles the point forever (BomberMoving from the Unity version).
 */
UCLASS(ClassGroup = (AtomDestiny), meta = (BlueprintSpawnableComponent))
class ATOMDESTINY_API UMenuShipMovementComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UMenuShipMovementComponent();

    virtual void TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;

protected:
    // World point the ship circles around
    UPROPERTY(EditAnywhere, meta = (DisplayName = "Destination"))
    FVector m_destination = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, meta = (DisplayName = "Speed (cm/s)", ClampMin = "0"))
    float m_speed = 700.f;

    UPROPERTY(EditAnywhere, meta = (DisplayName = "Angular speed (rad/s)", ClampMin = "0"))
    float m_angularSpeed = 0.1f;

    UPROPERTY(EditAnywhere, meta = (DisplayName = "Max bank (deg)", ClampMin = "0", ClampMax = "90"))
    float m_maxBank = 45.f;

    UPROPERTY(EditAnywhere, meta = (DisplayName = "Bank speed (deg/s)", ClampMin = "0"))
    float m_bankSpeed = 50.f;

private:
    float m_bank = 0.f;
};
