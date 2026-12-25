#include "HunterAnimation.h"

#include <Animation/AnimInstance.h>

#include <Components/SkeletalMeshComponent.h>

bool UHunterAnimation::TryResolveAnimator()
{
    if (m_animation.IsValid() && m_isWalkingProperty != nullptr)
        return true;

    if (!m_skeletalMeshComponent.IsValid())
        return false;

    UAnimInstance* animInstance = m_skeletalMeshComponent->GetAnimInstance();

    if (animInstance == nullptr)
        return false;

    m_animation = animInstance;

    if (m_isWalkingProperty == nullptr)
        m_isWalkingProperty = FindFProperty<FBoolProperty>(animInstance->GetClass(), TEXT("IsWalking"));

    return m_isWalkingProperty != nullptr;
}

void UHunterAnimation::InitializeComponent()
{
    Super::InitializeComponent();

    // Unit logic may call Walk() from BeginPlay before the anim instance exists; resolve when possible.
    check(m_skeletalMeshComponent.IsValid());
    TryResolveAnimator();
}

void UHunterAnimation::Idle()
{
    if (!TryResolveAnimator())
        return;

    m_isWalkingProperty->SetPropertyValue_InContainer(m_animation.Get(), false);
}

void UHunterAnimation::Walk()
{
    if (!TryResolveAnimator())
        return;

    m_isWalkingProperty->SetPropertyValue_InContainer(m_animation.Get(), true);
}

void UHunterAnimation::Attack()
{
    if (!TryResolveAnimator())
        return;

    m_isWalkingProperty->SetPropertyValue_InContainer(m_animation.Get(), false);
}