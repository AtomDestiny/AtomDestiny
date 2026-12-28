#include "Projectile/InstantTargetedProjectile.h"

#include <AtomDestiny/AtomDestinyGameStateBase.h>

#include <NiagaraComponent.h>

#include <AtomDestiny/Particle/Particle.h>
#include <AtomDestiny/Core/ObjectPool/ActorPool.h>
#include <AtomDestiny/Core/ActorComponentUtils.h>

AInstantTargetedProjectile::AInstantTargetedProjectile(const FObjectInitializer& objectInitializer):
    AProjectileBase(objectInitializer)
{
    m_niagaraComponent = objectInitializer.CreateDefaultSubobject<UNiagaraComponent>(this, TEXT("NiagaraComponent"));
}

void AInstantTargetedProjectile::Launch()
{
    Super::Launch();

    m_niagaraComponent->SetVariablePosition(FName("User.Origin"), GetPoints().spawnPosition);
    m_niagaraComponent->SetVariablePosition(FName("User.Target"), GetPoints().raycastHitPosition);
    m_niagaraComponent->SetVariableFloat(FName("User.Lifetime"), m_lifeTime);

    check(m_damageDelay < m_lifeTime);
    RunCoroutine(GenerateImpact());

    AtomDestiny::ObjectPool::Instance().Despawn(MakeWeakObjectPtr(this), m_lifeTime);
}

FVoidCoroutine AInstantTargetedProjectile::GenerateImpact()
{
    co_await Coroutines::Latent::Seconds(m_damageDelay);

    if (m_parameters.target != nullptr)
    {
        AtomDestiny::GetGameState(this)->AddDamage(this, EProjectileDamageOptions::RaycastHitPoint);
        AtomDestiny::ObjectPool::Instance().Spawn(m_impactPrefab, m_points.raycastHitPosition, FQuat::Identity);
    }
}
