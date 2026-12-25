#include "AtomDestinyGameStateBase.h"

#include <unordered_set>
#include <unordered_map>

// ReSharper disable once CppUnusedIncludeDirective
#include <AtomDestiny/Core/Hash.h>
#include <AtomDestiny/Core/Logger.h>
#include <AtomDestiny/Logic/UnitLogicBase.h>

#include <GameFramework/Actor.h>

#include <AtomDestiny/Core/ActorComponentUtils.h>
#include <AtomDestiny/Core/ObjectPool/ActorPool.h>
#include <AtomDestiny/Gameplay/SideDestination.h>

#include <GameFramework/Actor.h>

namespace
{
    constexpr double MinimalCriticalRange = 0;
    constexpr double MaximumCriticalRange = 100;

    FVector GetImpactPoint(const TScriptInterface<IProjectile>& projectile, const EProjectileDamageOptions options)
    {
        switch (options)
        {
            case EProjectileDamageOptions::ProjectilePoint:
                return CastChecked<AActor>(projectile.GetInterface())->GetActorLocation();

            case EProjectileDamageOptions::RaycastHitPoint:
                return projectile->GetPoints().raycastHitPosition;

            case EProjectileDamageOptions::TargetPoint:
                return projectile->GetParameters().target->GetActorLocation();

            case EProjectileDamageOptions::ImpactPoint:
            {
                const TOptional<FVector> impactPosition = projectile->GetPoints().impactPosition;
                return impactPosition.IsSet() ? impactPosition.GetValue() : CastChecked<AActor>(projectile.GetInterface())->GetActorLocation();
            }
        }

        return FVector{};
    }

    // calculates critical damage if it is possible
    double CalculatePossibleCriticalDamage(double criticalChance, double criticalRate, double damage)
    {
        if (const double generatedValue = FMath::RandRange(MinimalCriticalRange, MaximumCriticalRange); generatedValue < criticalChance)
            damage *= criticalRate;

        return damage;
    }

    UWorld* GetWorldFromWeaponParameters(const FWeaponParameters& parameters)
    {
        return parameters.owner != nullptr ? parameters.owner->GetWorld() : GEngine->GetCurrentPlayWorld();
    }

} // namespace

AAtomDestinyGameStateBase::AAtomDestinyGameStateBase()
{
    InitializeSides();
    InitializeEnemies();
}

void AAtomDestinyGameStateBase::AddUnit(TWeakObjectPtr<AActor> actor, EGameSide side)
{
    if (!actor.IsValid())
    {
        LOG_WARNING(TEXT("Trying to add invalid unit to game state"));
        return;
    }

    const FSharedGameStateUnitList* unitListPtr = m_activeUnits.Find(side);
    if (unitListPtr == nullptr)
    {
        LOG_WARNING(TEXT("Trying to add unit to game state with unsupported side %s"), *AtomDestiny::GameSide::ToString(side));
        return;
    }

    (*unitListPtr)->AddUnique(actor);
}

void AAtomDestinyGameStateBase::RemoveUnit(TWeakObjectPtr<AActor> actor, EGameSide side)
{
    if (!actor.IsValid())
    {
        LOG_WARNING(TEXT("Trying to remove invalid unit from game state"));
        return;
    }

    const FSharedGameStateUnitList* unitListPtr = m_activeUnits.Find(side);
    if (unitListPtr == nullptr)
    {
        LOG_WARNING(TEXT("Trying to remove unit from game state with unsupported side %s"), *AtomDestiny::GameSide::ToString(side));
        return;
    }

    (*unitListPtr)->Remove(actor);
}

void AAtomDestinyGameStateBase::MoveUnit(TWeakObjectPtr<AActor> actor, EGameSide from, EGameSide to)
{
    RemoveUnit(actor, from);
    AddUnit(std::move(actor), to);
}

AActor* AAtomDestinyGameStateBase::GetDestination(const EGameSide side) const
{
    return ASideDestination::FindForSide(this, side);
}

bool AAtomDestinyGameStateBase::IsEnemiesExist(EGameSide side) const
{
    return m_enemies.Contains(side);
}

const FEnemiesList& AAtomDestinyGameStateBase::GetEnemies(EGameSide side) const
{
    return m_enemies[side];
}

void AAtomDestinyGameStateBase::AddDamage(const TScriptInterface<IProjectile>& projectile, EProjectileDamageOptions options)
{
    if (projectile == nullptr)
        return;

    if (const FWeaponParameters& weaponParameters = projectile->GetParameters(); weaponParameters.explosionRadius > 0)
    {
        const FVector impactPoint = GetImpactPoint(projectile, options);
        const UWorld* world = GetWorldFromWeaponParameters(weaponParameters);

        FCollisionShape sphere;
        sphere.SetSphere(weaponParameters.explosionRadius);

        if (TArray<FOverlapResult> collisionResult; world->OverlapMultiByObjectType(collisionResult, impactPoint, FQuat::Identity, FCollisionObjectQueryParams::DefaultObjectQueryParam, sphere))
        {
            std::unordered_set<AActor*> filteredActors;

            for (const FOverlapResult& overlapResult : collisionResult)
            {
                if (AActor* actor = overlapResult.GetActor(); !filteredActors.contains(actor))
                {
                    filteredActors.insert(actor);

                    if (const TScriptInterface<IParameters> parameters = AtomDestiny::Utils::GetInterface<IParameters>(actor); parameters != nullptr)
                        AddDamageToState(parameters, weaponParameters);
                }
            }
        }
    }
    else
    {
        if (const TScriptInterface<IParameters> parameters = AtomDestiny::Utils::GetInterface<IParameters>(weaponParameters.target.Get()); parameters != nullptr)
            AddDamageToState(parameters, weaponParameters);
    }
}

void AAtomDestinyGameStateBase::AddDamageToState(const TScriptInterface<IParameters>& objectState, const FWeaponParameters& parameters)
{
    if (objectState == nullptr)
        return;

    double resultDamage = parameters.damage;

    if (parameters.criticalChance > 0 && parameters.criticalRate > 1)
        resultDamage = CalculatePossibleCriticalDamage(parameters.criticalChance, parameters.criticalRate, resultDamage);

    objectState->AddDamage(resultDamage, parameters.weaponType, parameters.owner.Get());
}

void AAtomDestinyGameStateBase::HandleBeginPlay()
{
    // specially added before parent call
    // Super::HandleBeginPlay will call BeginPlay for all actors
    UUnitLogicBase::unitCreated.AddDynamic(this, &AAtomDestinyGameStateBase::OnUnitCreated);
    UUnitLogicBase::unitDestroyed.AddDynamic(this, &AAtomDestinyGameStateBase::OnUnitDestroyed);
    UUnitLogicBase::unitSideChanged.AddDynamic(this, &AAtomDestinyGameStateBase::OnUnitSideChanged);

    Super::HandleBeginPlay();
}

void AAtomDestinyGameStateBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    Super::EndPlay(EndPlayReason);

    UUnitLogicBase::unitCreated.RemoveDynamic(this, &AAtomDestinyGameStateBase::OnUnitCreated);
    UUnitLogicBase::unitDestroyed.RemoveDynamic(this, &AAtomDestinyGameStateBase::OnUnitDestroyed);
    UUnitLogicBase::unitSideChanged.RemoveDynamic(this, &AAtomDestinyGameStateBase::OnUnitSideChanged);

    m_activeUnits.Reset();
    m_enemies.Reset();

    AtomDestiny::ObjectPool::Instance().Reset();
}

void AAtomDestinyGameStateBase::OnUnitCreated(AActor* actor, EGameSide side, EADUnitType)
{
    AddUnit(MakeWeakObjectPtr(actor), side);
}

void AAtomDestinyGameStateBase::OnUnitDestroyed(AActor* actor, EGameSide side, EADUnitType)
{
    RemoveUnit(MakeWeakObjectPtr(actor), side);
}

void AAtomDestinyGameStateBase::OnUnitSideChanged(AActor* actor, EGameSide oldSide, EGameSide newSide)
{
    MoveUnit(MakeWeakObjectPtr(actor), oldSide, newSide);
}

void AAtomDestinyGameStateBase::InitializeSides()
{
    constexpr auto lastSide = static_cast<uint8>(EGameSide::None);

    for (uint8 side = 0; side < lastSide; ++side)
    {
        if (const EGameSide currentSide = static_cast<EGameSide>(side); !m_activeUnits.Contains(currentSide))
        {
            TSharedPtr<FGameStateUnitList> ptr { new FGameStateUnitList() };
            m_activeUnits.Add(currentSide, std::move(ptr));
        }
    }
}

void AAtomDestinyGameStateBase::InitializeEnemies()
{
    for (const auto& [side, list] : m_activeUnits)
    {
        m_enemies.Add(side, FEnemiesList{});

        for (const auto& [s, l] : m_activeUnits)
        {
            if (side != s && side != EGameSide::None)
                m_enemies[side].Add(m_activeUnits[s]);
        }
    }
}
