#pragma once

#include "CoreMinimal.h"

#include "Projectile/ProjectileBase.h"

#include <AtomDestiny/Coroutines/Coroutines.h>

#include "InstantTargetedProjectile.generated.h"

class UNiagaraComponent;

///
/// Represents laser shot, that deals damage and spawns impact particle,
/// driven by raycasted weapon controller.
//
UCLASS(ClassGroup=(AtomDestiny), meta=(BlueprintSpawnableComponent))
class ATOMDESTINY_API AInstantTargetedProjectile : public AProjectileBase
{
    GENERATED_BODY()

public:
    explicit AInstantTargetedProjectile(const FObjectInitializer& objectInitializer = FObjectInitializer::Get());

    // Base values initialization to projectile and generating impact prefab
    void Launch() override;

protected:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (DisplayName = "Niagara component"))
    TObjectPtr<UNiagaraComponent> m_niagaraComponent;

private:
    // Generates impact damage and particle
    FVoidCoroutine GenerateImpact();

    // Time after spawn to add damage
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (DisplayName = "Add damage delay", AllowPrivateAccess = "true"))
    double m_damageDelay = 0.1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (DisplayName = "Lifetime (s)", AllowPrivateAccess = "true"))
    double m_lifeTime = 0.6;
};
