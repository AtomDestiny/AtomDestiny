#include "RocketBase.h"

#include <Components/BoxComponent.h>

#include <AtomDestiny/Core/ObjectPool/ActorPool.h>
#include <AtomDestiny/Core/ActorUtils.h>
#include <AtomDestiny/Core/Tags.h>

#include <AtomDestiny/AtomDestinyGameStateBase.h>

namespace
{
    FVector GetOverlapPoint(const AActor* rocket, const AActor* other)
    {
        if (const auto primitive = Cast<UPrimitiveComponent>(other->GetRootComponent()))
        {
            if (FVector closestPoint{}; primitive->GetClosestPointOnCollision(rocket->GetActorLocation(), closestPoint) > 0.f)
                return closestPoint;
        }

        return rocket->GetActorLocation();
    }
}

ARocketBase::ARocketBase(const FObjectInitializer& objectInitializer):
    AProjectileBase(objectInitializer)
{
    if (RootComponent == nullptr)
    {
        m_boxCollider = objectInitializer.CreateDefaultSubobject<UBoxComponent>(this, TEXT("BoxCollider"));
        m_boxCollider->SetGenerateOverlapEvents(true);
        m_boxCollider->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

        RootComponent = m_boxCollider;
    }

    PrimaryActorTick.bCanEverTick = true;
}

void ARocketBase::BeginPlay()
{
    Super::BeginPlay();

    m_startLifeTime = m_lifeTime;

    AtomDestiny::ObjectPool::Instance().Preload(m_tracePrefab);

    if (IsHidden())
    {
        AtomDestiny::Utils::SetActorEditorActive(this, false);
    }
}

void ARocketBase::Launch()
{
    Super::Launch();

    check(m_tracePrefab != nullptr);
    check(m_rocketEngine != nullptr);
    check(m_parameters.target != nullptr);
    ensureMsgf(m_parameters.explosionRadius > 0.0, TEXT("Rocket %s launched by weapon with zero explosion radius"), *GetName());

    const FVector enginePoint = m_rocketEngine->GetComponentLocation();
    const FQuat lookRotation = FQuat::MakeFromRotationVector(m_rocketEngine->GetForwardVector());

    m_trace = AtomDestiny::ObjectPool::Instance().Spawn(m_tracePrefab, enginePoint, lookRotation);

    SetOwner(nullptr);
}

void ARocketBase::OnDisabled()
{
    if (m_trace.IsValid())
    {
        AtomDestiny::ObjectPool::Instance().Despawn(m_trace);
    }

    m_trace.Reset();

    Super::OnDisabled();

    m_lifeTime = m_startLifeTime;
    m_locked = false;
    m_launched = false;
}

FVoidCoroutine ARocketBase::LockOn()
{
    if (m_activationTime <= m_lockedTime)
    {
        co_await Coroutines::Latent::Seconds(m_activationTime);
        m_launched = true;

        co_await Coroutines::Latent::Seconds(m_lockedTime - m_activationTime);
        m_locked = true;
    }
    else
    {
        co_await Coroutines::Latent::Seconds(m_lockedTime);
        m_locked = true;

        co_await Coroutines::Latent::Seconds(m_activationTime - m_lockedTime);
        m_launched = true;
    }
}

void ARocketBase::NotifyActorBeginOverlap(AActor* other)
{
    if (!m_launched || (m_parameters.owner.IsValid() && m_parameters.owner.Get() == other) || other->ActorHasTag(AtomDestiny::Tags::Projectile))
        return;

    m_points.impactPosition = GetOverlapPoint(this, other);

    AtomDestiny::GetGameState(this)->AddDamage(this, EProjectileDamageOptions::ImpactPoint);
    AtomDestiny::ObjectPool::Instance().Spawn(m_impactPrefab, m_points.impactPosition.GetValue(), FQuat::Identity);

    AtomDestiny::ObjectPool::Instance().Despawn(this);
}

void ARocketBase::Tick(float deltaSeconds)
{
    Super::Tick(deltaSeconds);

    m_lifeTime -= static_cast<double>(deltaSeconds);

    if (m_lifeTime <= 0)
    {
        AtomDestiny::ObjectPool::Instance().Spawn(m_impactPrefab, GetActorTransform().GetLocation(), FQuat::Identity);
        AtomDestiny::ObjectPool::Instance().Despawn(this);

        return;
    }

    Move(deltaSeconds);
    UpdateTrace();
}

void ARocketBase::Move(const float deltaSeconds)
{
    if (m_locked)
    {
        const FVector actorPosition = GetActorLocation();
        const FVector targetVector = m_parameters.target.IsValid() ? m_parameters.target->GetActorLocation() - actorPosition : m_points.targetPosition - actorPosition;
        const FQuat targetRotation = targetVector.ToOrientationQuat();

        SetActorRotation(FMath::QInterpConstantTo(GetActorQuat(), targetRotation, deltaSeconds, m_angularSpeed));
    }

    SetActorLocation(GetActorLocation() + GetActorForwardVector() * m_speed * deltaSeconds);
}

void ARocketBase::UpdateTrace() const
{
    if (!m_trace.IsValid())
        return;

    m_trace->SetActorLocation(m_rocketEngine->GetComponentLocation());
    m_trace->SetActorRotation(FQuat::FindBetweenVectors(m_rocketEngine->GetForwardVector(), FVector::ForwardVector));
}
