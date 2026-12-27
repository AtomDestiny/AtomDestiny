#pragma once

class UUnitParameters;
class UUnitState;
class UUnitLogic;
class USceneComponent;
class UHealthBarComponent;
class UUnitMovementComponent;
class UUnitScrapDestroy;
class UUnitTeamColor;

#include <Runtime/Engine/Classes/GameFramework/Pawn.h>

#include "DefaultUnit.generated.h"

///
/// Represents default unit with basic components.
/// It consists of Box collider, Unit parameters (heath and defense),
/// Unit state (massive API to unit info and control), Ground point, Movement component and
/// Unit logic (AI control component).
///
UCLASS(BlueprintType, Blueprintable, meta=(ShortTooltip="Default unit with basic needed components to participate at Atom Destiny game"))
class ADefaultUnit : public APawn
{
    GENERATED_BODY()

public:
    explicit ADefaultUnit(const FObjectInitializer& objectInitializer = FObjectInitializer::Get());

    void BeginPlay() override;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (DisplayName = "Box collider"))
    TObjectPtr<USceneComponent> m_boxComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (DisplayName = "Ground point"))
    TObjectPtr<USceneComponent> m_groundPoint;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (DisplayName = "Health bar"))
    TObjectPtr<UHealthBarComponent> m_healthBar;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (DisplayName = "Unit state"))
    TObjectPtr<UUnitState> m_unitState;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (DisplayName = "Unit logic"))
    TObjectPtr<UUnitLogic> m_unitLogic;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (DisplayName = "Unit parameters"))
    TObjectPtr<UUnitParameters> m_unitParameters;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (DisplayName = "Unit movement"))
    TObjectPtr<UUnitMovementComponent> m_unitMovement;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (DisplayName = "Unit destroy behaviour"))
    TObjectPtr<UUnitScrapDestroy> m_unitDestroy;

    // Paints unit with its side team color
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (DisplayName = "Team color"))
    TObjectPtr<UUnitTeamColor> m_teamColor;

private:
    void SetupTags();
};
