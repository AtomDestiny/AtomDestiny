#pragma once

#include "AtomDestiny/Unit/UnitAnimationBase.h"

#include "HunterAnimation.generated.h"

class UAnimInstance;

///
/// Represents move animation controller for Hunter unit
///
UCLASS(ClassGroup=(AtomDestiny), meta=(BlueprintSpawnableComponent))
class ATOMDESTINY_API UHunterAnimation final : public UUnitAnimationBase
{
    GENERATED_BODY()

protected:
    void InitializeComponent() override;

    void Idle() override;
    void Walk() override;
    void Attack() override;

private:
    bool TryResolveAnimator();

    TWeakObjectPtr<UAnimInstance> m_animation;
    FBoolProperty* m_isWalkingProperty = nullptr;
};