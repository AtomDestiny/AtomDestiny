#include "CommanderController.h"

#include "AtomDestinyGameStateBase.h"
#include "Gameplay/AtomDestinyGameInstance.h"
#include "Gameplay/UnitCatalog.h"
#include "Gameplay/UnitStorage.h"
#include "Core/ObjectPool/ActorPool.h"
#include "Core/ActorComponentUtils.h"
#include "Core/Logger.h"
#include "Logic/UnitLogic.h"
#include "Unit/UnitState.h"
#include "Misc/FloorGrid.h"
#include "Misc/PlacementPointer.h"
#include "UI/TrainingMainWidget.h"

#include <Components/SkinnedMeshComponent.h>
#include <Components/StaticMeshComponent.h>
#include <GameFramework/Pawn.h>
#include <Materials/MaterialInterface.h>
#include <InputAction.h>
#include <InputMappingContext.h>
#include <EngineUtils.h>
#include <TimerManager.h>
#include <DrawDebugHelpers.h>
#include <HAL/IConsoleManager.h>

namespace
{
    const TAutoConsoleVariable<int32> VarDebugUnitDestination(TEXT("ad.DebugUnitDestination"), 0, TEXT("Draw navigation goal for the selected unit (0=off, 1=on). Select a unit with LMB after battle starts."), ECVF_Cheat);

    bool IsVarDebugUnitDestinationUnchecked()
    {
        return VarDebugUnitDestination.GetValueOnGameThread() == 0;
    }

    FVector GetUnitDebugOrigin(const APawn* pawn)
    {
        if (pawn == nullptr)
            return FVector::ZeroVector;

        if (const auto unitState = pawn->FindComponentByClass<UUnitState>())
            return unitState->GetGroundPoint<FVector>();

        return pawn->GetActorLocation();
    }

    void ReleaseTrainingUnitToPool(APawn* pawn)
    {
        if (pawn == nullptr)
            return;

        AtomDestiny::ObjectPool::Instance().Despawn(MakeWeakObjectPtr(pawn));
    }

    void MapKey(UInputMappingContext* context, const UInputAction* action, const FKey& key, bool isNegate = false, bool isSwizzle = false,
        EInputAxisSwizzle swizzleOrder = EInputAxisSwizzle::YXZ, bool isAddChord = false, UInputAction* chordAct = nullptr)
    {
        auto& mapping = context->MapKey(action, key);
        UObject* outer = context->GetOuter();

        if (isNegate)
        {
            auto* negate = NewObject<UInputModifierNegate>(outer);
            mapping.Modifiers.Add(negate);
        }

        if (isAddChord)
        {
            auto *extTrig = NewObject<UInputTriggerChordAction>(outer);
            extTrig->ChordAction = chordAct;
            mapping.Triggers.Add(extTrig);
        }

        if (isSwizzle)
        {
            auto* swizzle = NewObject<UInputModifierSwizzleAxis>(outer);
            swizzle->Order = swizzleOrder;
            mapping.Modifiers.Add(swizzle);
        }
    }
} // namespace

ACommanderController::ACommanderController(const FObjectInitializer& objectInitializer)
    : Super(objectInitializer)
{
    bEnableMouseOverEvents = true;
    bEnableClickEvents = true;
    bShowMouseCursor = true;
    bShouldPerformFullTickWhenPaused = true;
}

void ACommanderController::SetupInputComponent()
{
    Super::SetupInputComponent();

    m_pawnMappingContext = NewObject<UInputMappingContext>(this);

    m_actionMove = NewObject<UInputAction>(this);
    m_actionMove->ValueType = EInputActionValueType::Axis3D;

    m_actionLook = NewObject<UInputAction>(this);
    m_actionLook->ValueType = EInputActionValueType::Axis2D;

    m_actionRoll = NewObject<UInputAction>(this);
    m_actionRoll->ValueType = EInputActionValueType::Axis1D;

    m_actionReset = NewObject<UInputAction>(this);
    m_actionReset->ValueType = EInputActionValueType::Boolean;

    m_actionLClick = NewObject<UInputAction>(this);
    m_actionLClick->ValueType = EInputActionValueType::Boolean;

    m_actionEndSetupArmy = NewObject<UInputAction>(this);
    m_actionEndSetupArmy->ValueType = EInputActionValueType::Boolean;

    m_actionRClick = NewObject<UInputAction>(this);
    m_actionRClick->ValueType = EInputActionValueType::Boolean;

    MapKey(m_pawnMappingContext, m_actionLClick, EKeys::LeftMouseButton);
    MapKey(m_pawnMappingContext, m_actionRClick, EKeys::RightMouseButton);

    MapKey(m_pawnMappingContext, m_actionReset, EKeys::R);

    MapKey(m_pawnMappingContext, m_actionMove, EKeys::E);
    MapKey(m_pawnMappingContext, m_actionMove, EKeys::Q, true);
    MapKey(m_pawnMappingContext, m_actionMove, EKeys::D, false, true);
    MapKey(m_pawnMappingContext, m_actionMove, EKeys::A, true, true);
    MapKey(m_pawnMappingContext, m_actionMove, EKeys::W, false, true, EInputAxisSwizzle::ZYX);
    MapKey(m_pawnMappingContext, m_actionMove, EKeys::S, true, true, EInputAxisSwizzle::ZYX);
    MapKey(m_pawnMappingContext, m_actionMove, EKeys::MouseScrollUp, false, true, EInputAxisSwizzle::ZYX);
    MapKey(m_pawnMappingContext, m_actionMove, EKeys::MouseScrollDown, true, true, EInputAxisSwizzle::ZYX);

    MapKey(m_pawnMappingContext, m_actionEndSetupArmy, EKeys::SpaceBar);

    if (enableMouseLook)
    {
        MapKey(m_pawnMappingContext, m_actionLook, EKeys::MouseY,
            false, false, EInputAxisSwizzle::YXZ, true, m_actionLClick);
        MapKey(m_pawnMappingContext, m_actionLook, EKeys::MouseX, false, true,
            EInputAxisSwizzle::YXZ, true, m_actionLClick);
    }
}

void ACommanderController::BeginPlay()
{
    Super::BeginPlay();

    FActorSpawnParameters spawnParams;
    spawnParams.Owner = this;
    spawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    m_placementPointer = GetWorld()->SpawnActor<APlacementPointer>(APlacementPointer::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, spawnParams);

    if (m_placementPointer != nullptr)
        m_placementPointer->HidePointer();

    UUnitLogicBase::unitDestroyed.AddDynamic(this, &ACommanderController::OnUnitDestroyed);

    TryRestoreTacticsLayout();
}

void ACommanderController::EndPlay(const EEndPlayReason::Type endPlayReason)
{
    UUnitLogicBase::unitDestroyed.RemoveDynamic(this, &ACommanderController::OnUnitDestroyed);

    Super::EndPlay(endPlayReason);
}

void ACommanderController::SetTrainingWidget(UTrainingMainWidget* widget)
{
    m_trainingWidget = widget;
}

void ACommanderController::ClearSetupUnits()
{
    ClearSetupUnitHover();

    // Do not Destroy() here: OpenLevel unloads the Training map and removes actors with their timers.
    m_setupPlacedUnits.Empty();
}

void ACommanderController::ClearAllSetupUnits()
{
    if (!m_armySetupActive)
        return;

    for (const auto& [p, layout] : m_setupPlacedUnits)
    {
        if (APawn* pawn = p.Get(); pawn != nullptr)
            ReleaseTrainingUnitToPool(pawn);
    }

    ClearSetupUnitHover();
    m_setupPlacedUnits.Empty();
}

void ACommanderController::TryFinishArmySetup() const
{
    if (!m_armySetupActive || !m_trainingWidget.IsValid())
        return;

    m_trainingWidget->EndArmySetup();
}

void ACommanderController::OnSetupArmyModeChanged(bool setupArmy)
{
    m_armySetupActive = setupArmy;

    if (UWorld* world = GetWorld())
    {
        for (TActorIterator<AFloorGrid> it(world); it; ++it)
        {
            it->SetupVisibility(setupArmy);
        }
    }

    if (setupArmy)
        return;

    ClearSetupUnitHover();

    SaveTacticsLayoutToGameInstance();

    if (m_placementPointer != nullptr)
        m_placementPointer->HidePointer();

    TArray<TWeakObjectPtr<APawn>> unitsToActivate;
    unitsToActivate.Reserve(m_setupPlacedUnits.Num());
    for (const FSetupPlacedUnitEntry& entry : m_setupPlacedUnits)
    {
        unitsToActivate.Add(entry.pawn);
    }
    m_setupPlacedUnits.Empty();

    if (unitsToActivate.Num() == 0 || GetWorld() == nullptr)
        return;

    GetWorld()->GetTimerManager().SetTimerForNextTick(
        FTimerDelegate::CreateWeakLambda(this, [unitsToActivate]()
        {
            for (const TWeakObjectPtr<APawn>& weakPawn : unitsToActivate)
            {
                APawn* pawn = weakPawn.Get();
                if (pawn == nullptr)
                    continue;

                if (UUnitLogicBase* logic = pawn->FindComponentByClass<UUnitLogicBase>())
                    logic->Activate();
            }
        }));
}

bool ACommanderController::IsGridPointerActive() const
{
    return m_armySetupActive;
}

bool ACommanderController::TryGetGridCellUnderCursor(AFloorGrid*& outGrid, FVector& outCellCenter) const
{
    outGrid = nullptr;

    FHitResult hit;
    if (!GetHitResultUnderCursor(ECC_Visibility, false, hit))
        return false;

    outGrid = Cast<AFloorGrid>(hit.GetActor());
    if (outGrid == nullptr)
        return false;

    outCellCenter = outGrid->SnapWorldLocationToCellCenter(hit.Location);
    return true;
}

bool ACommanderController::ProjectToGround(const FVector& cellCenter, FVector& outGroundLocation) const
{
    const FVector traceStart = cellCenter + FVector(0.f, 0.f, 5000.f);
    const FVector traceEnd = cellCenter - FVector(0.f, 0.f, 5000.f);

    FHitResult hit;
    FCollisionQueryParams params(SCENE_QUERY_STAT(UnitPlacementGround), false, GetPawn());
    if (m_placementPointer != nullptr)
        params.AddIgnoredActor(m_placementPointer);

    if (!GetWorld()->LineTraceSingleByChannel(hit, traceStart, traceEnd, ECC_WorldStatic, params))
        return false;

    outGroundLocation = hit.ImpactPoint;
    return true;
}

FRotator ACommanderController::ComputeFacingRotation(const FVector& location, const EGameSide placementSide) const
{
    const AAtomDestinyGameStateBase* gameState = GetWorld()->GetGameState<AAtomDestinyGameStateBase>();
    if (gameState == nullptr)
        return FRotator::ZeroRotator;

    const AActor* sideDestination = gameState->GetDestination(placementSide);
    if (sideDestination == nullptr)
        return FRotator::ZeroRotator;

    FVector direction = sideDestination->GetActorLocation() - location;
    direction.Z = 0.f;
    if (direction.IsNearlyZero())
        return FRotator::ZeroRotator;

    FRotator rotation = direction.Rotation();
    rotation.Yaw = FMath::GridSnap(rotation.Yaw, 90.f);
    rotation.Pitch = 0.f;
    rotation.Roll = 0.f;
    return rotation;
}

void ACommanderController::AlignUnitGroundPoint(APawn* pawn, const FVector& groundLocation)
{
    if (pawn == nullptr)
        return;

    const UUnitState* unitState = pawn->FindComponentByClass<UUnitState>();
    if (unitState == nullptr)
    {
        pawn->SetActorLocation(groundLocation);
        return;
    }

    const TWeakObjectPtr<USceneComponent> groundPoint = unitState->GetGroundPoint<USceneComponent>();
    if (!groundPoint.IsValid())
    {
        pawn->SetActorLocation(groundLocation);
        return;
    }

    const FVector offset = groundLocation - groundPoint->GetComponentLocation();
    pawn->SetActorLocation(pawn->GetActorLocation() + offset);
}

APawn* ACommanderController::SpawnTrainingUnitAt(
    const EADUnitType unitType,
    const EGameSide placementSide,
    const FVector& groundLocation,
    const FRotator& facingRotation)
{
    if (unitType == EADUnitType::None || GetWorld() == nullptr)
        return nullptr;

    const AtomDestiny::UnitStorage& storage = AtomDestiny::UnitStorage::Instance();
    const TOptional<FUnitInfo> unitInfo = storage.GetInfo(unitType);
    if (!unitInfo.IsSet() || unitInfo->prefab == nullptr)
        return nullptr;

    TWeakObjectPtr<AActor> spawnedActor = AtomDestiny::ObjectPool::Instance().Spawn(unitInfo->prefab, groundLocation, facingRotation.Quaternion());

    const auto pawn = Cast<APawn>(spawnedActor.Get());
    if (pawn == nullptr)
        return nullptr;

    // Unit stays inactive until army setup ends, team color follows the side by itself
    if (UUnitLogicBase* logic = pawn->FindComponentByClass<UUnitLogicBase>())
    {
        logic->SetSide(placementSide);
        logic->Deactivate();
    }

    AlignUnitGroundPoint(pawn, groundLocation);
    pawn->SetActorRotation(facingRotation);

    FSetupPlacedUnitEntry entry;
    entry.pawn = pawn;
    entry.layout.unitType = unitType;
    entry.layout.side = placementSide;
    entry.layout.location = groundLocation;
    entry.layout.rotation = facingRotation;

    m_setupPlacedUnits.Add(entry);

    return pawn;
}

TArray<FTacticsLayoutElement> ACommanderController::BuildTacticsLayoutSnapshot() const
{
    TArray<FTacticsLayoutElement> snapshot;
    snapshot.Reserve(m_setupPlacedUnits.Num());

    for (const auto& [pawn, layout] : m_setupPlacedUnits)
    {
        snapshot.Add(layout);
    }

    return snapshot;
}

void ACommanderController::SaveTacticsLayoutToGameInstance() const
{
    if (UAtomDestinyGameInstance* gameInstance = Cast<UAtomDestinyGameInstance>(GetGameInstance()))
        gameInstance->SaveTacticsLayout(BuildTacticsLayoutSnapshot());
}

void ACommanderController::PersistTacticsLayoutForNextVisit() const
{
    if (m_setupPlacedUnits.Num() > 0)
        SaveTacticsLayoutToGameInstance();
}

void ACommanderController::TryRestoreTacticsLayout()
{
    if (m_tacticsLayoutRestored)
        return;

    // Player already placed units this visit — do not spawn saved layout on top.
    if (m_setupPlacedUnits.Num() > 0)
    {
        m_tacticsLayoutRestored = true;
        return;
    }

    const auto world = GetWorld();
    if (world == nullptr)
        return;

    AtomDestiny::EnsureUnitCatalogLoaded();

    if (world->GetGameState<AAtomDestinyGameStateBase>() == nullptr)
    {
        if (m_restoreLayoutAttempts < 10)
        {
            ++m_restoreLayoutAttempts;
            world->GetTimerManager().SetTimerForNextTick(
                FTimerDelegate::CreateWeakLambda(this, [this]()
                {
                    TryRestoreTacticsLayout();
                })
            );
        }
        else
        {
            m_tacticsLayoutRestored = true;
        }

        return;
    }

    m_tacticsLayoutRestored = true;

    UAtomDestinyGameInstance* gameInstance = Cast<UAtomDestinyGameInstance>(GetGameInstance());
    if (gameInstance == nullptr)
        return;

    // Came from the setup boards in the main menu: no placement on the map, battle starts at once
    if (gameInstance->IsTrainingBoardBattle())
    {
        SpawnTrainingBoardAndStartBattle(gameInstance->GetTrainingBoard());
        return;
    }

    if (!gameInstance->HasSavedTacticsLayout())
        return;

    const TArray<FTacticsLayoutElement> savedLayout = gameInstance->GetTacticsLayout();

    for (const FTacticsLayoutElement& element : savedLayout)
    {
        if (element.unitType == EADUnitType::None)
            continue;

        SpawnTrainingUnitAt(element.unitType, element.side, element.location, element.rotation);
    }
}

void ACommanderController::SpawnTrainingBoardAndStartBattle(const TArray<FTrainingBoardElement>& board)
{
    UWorld* world = GetWorld();
    if (world == nullptr)
        return;

    TMap<EGameSide, AFloorGrid*> grids;
    for (TActorIterator<AFloorGrid> it(world); it; ++it)
    {
        grids.Add(it->GetSide(), *it);
    }

    for (const FTrainingBoardElement& element : board)
    {
        if (element.unitType == EADUnitType::None)
            continue;

        AFloorGrid* const* gridPtr = grids.Find(element.side);
        if (gridPtr == nullptr)
        {
            LOG_WARNING(TEXT("Training board: no grid for side %s"), *AtomDestiny::GameSide::ToString(element.side));
            continue;
        }

        const AFloorGrid* grid = *gridPtr;

        // Board row 0 is the far edge of the grid (max X for the top camera), board columns go along grid Y
        const int32 firstCellX = grid->GetCellCountX() - element.row - element.size;
        const int32 lastCellX = grid->GetCellCountX() - 1 - element.row;
        const int32 firstCellY = element.column;
        const int32 lastCellY = element.column + element.size - 1;

        if (firstCellX < 0 || lastCellX >= grid->GetCellCountX() || firstCellY < 0 || lastCellY >= grid->GetCellCountY())
        {
            LOG_WARNING(TEXT("Training board: unit at row %d column %d does not fit the %s grid"), element.row, element.column, *AtomDestiny::GameSide::ToString(element.side));
            continue;
        }

        // Center of the square occupied by the unit
        const FVector center = (grid->GetCellCenterWorld(firstCellX, firstCellY) + grid->GetCellCenterWorld(lastCellX, lastCellY)) * 0.5f;

        FVector groundLocation = center;
        ProjectToGround(center, groundLocation);

        SpawnTrainingUnitAt(element.unitType, element.side, groundLocation, ComputeFacingRotation(groundLocation, element.side));
    }

    // Hides the grids and activates the spawned units on the next tick
    OnSetupArmyModeChanged(false);
}

void ACommanderController::TryPlaceUnitAtCursor()
{
    if (!IsGridPointerActive() || m_trainingWidget == nullptr)
        return;

    const EADUnitType unitType = m_trainingWidget->GetSelectedUnitType();
    if (unitType == EADUnitType::None)
        return;

    AFloorGrid* grid = nullptr;
    FVector cellCenter = FVector::ZeroVector;
    if (!TryGetGridCellUnderCursor(grid, cellCenter))
        return;

    const EGameSide placementSide = grid->GetSide();

    FVector groundLocation = FVector::ZeroVector;
    if (!ProjectToGround(cellCenter, groundLocation))
        return;

    const FRotator facingRotation = ComputeFacingRotation(groundLocation, placementSide);

    SpawnTrainingUnitAt(unitType, placementSide, groundLocation, facingRotation);
}

void ACommanderController::TryRemoveHoveredSetupUnit()
{
    if (!IsGridPointerActive())
        return;

    APawn* pawn = m_hoveredSetupUnit.Get();
    if (pawn == nullptr)
        pawn = FindSetupUnitUnderCursor();

    if (pawn == nullptr)
        return;

    RemoveSetupUnit(pawn);
}

bool ACommanderController::IsSetupPlacedUnit(const APawn* pawn) const
{
    if (pawn == nullptr)
        return false;

    return m_setupPlacedUnits.ContainsByPredicate(
        [pawn](const FSetupPlacedUnitEntry& entry) { return entry.pawn.Get() == pawn; });
}

APawn* ACommanderController::FindSetupUnitUnderCursor() const
{
    FHitResult hit;

    if (GetHitResultUnderCursor(ECC_Pawn, false, hit))
    {
        if (const auto pawn = Cast<APawn>(hit.GetActor()); IsSetupPlacedUnit(pawn))
            return pawn;
    }

    if (GetHitResultUnderCursor(ECC_Visibility, false, hit))
    {
        if (const auto pawn = Cast<APawn>(hit.GetActor()); IsSetupPlacedUnit(pawn))
            return pawn;
    }

    return nullptr;
}

void ACommanderController::SetSetupUnitHighlighted(const APawn* pawn, const bool bHighlighted) const
{
    if (pawn == nullptr)
        return;

    UMaterialInterface* overlay = bHighlighted ? m_highlightOverlayMaterial.LoadSynchronous() : nullptr;

    // Unit meshes only, health bar widget is a mesh component too
    for (UMeshComponent* mesh : AtomDestiny::Utils::GetComponents<UMeshComponent>(pawn))
    {
        if (mesh->IsA<UStaticMeshComponent>() || mesh->IsA<USkinnedMeshComponent>())
            mesh->SetOverlayMaterial(overlay);
    }
}

void ACommanderController::ClearSetupUnitHover()
{
    if (const auto hoveredPawn = m_hoveredSetupUnit.Get())
        SetSetupUnitHighlighted(hoveredPawn, false);

    m_hoveredSetupUnit.Reset();
}

void ACommanderController::UpdateSetupUnitHover()
{
    if (!IsGridPointerActive())
    {
        ClearSetupUnitHover();
        return;
    }

    APawn* hoveredPawn = FindSetupUnitUnderCursor();
    if (m_hoveredSetupUnit.Get() == hoveredPawn)
        return;

    if (APawn* previousPawn = m_hoveredSetupUnit.Get())
        SetSetupUnitHighlighted(previousPawn, false);

    m_hoveredSetupUnit = hoveredPawn;

    if (hoveredPawn != nullptr)
        SetSetupUnitHighlighted(hoveredPawn, true);
}

void ACommanderController::RemoveSetupUnit(APawn* pawn)
{
    if (pawn == nullptr)
        return;

    int32 unitIndex = INDEX_NONE;
    for (int32 index = 0; index < m_setupPlacedUnits.Num(); ++index)
    {
        if (m_setupPlacedUnits[index].pawn.Get() == pawn)
        {
            unitIndex = index;
            break;
        }
    }

    if (unitIndex == INDEX_NONE)
        return;

    if (m_hoveredSetupUnit.Get() == pawn)
        m_hoveredSetupUnit.Reset();

    SetSetupUnitHighlighted(pawn, false);
    ReleaseTrainingUnitToPool(pawn);

    m_setupPlacedUnits.RemoveAt(unitIndex);
}

void ACommanderController::UpdatePlacementPointer() const
{
    if (m_placementPointer == nullptr)
        return;

    if (!IsGridPointerActive())
    {
        m_placementPointer->HidePointer();
        return;
    }

    AFloorGrid* grid = nullptr;
    FVector cellCenter = FVector::ZeroVector;
    if (!TryGetGridCellUnderCursor(grid, cellCenter))
    {
        m_placementPointer->HidePointer();
        return;
    }

    m_placementPointer->ShowAt(cellCenter);
}

void ACommanderController::PlayerTick(float deltaTime)
{
    Super::PlayerTick(deltaTime);

    UpdateSetupUnitHover();
    UpdatePlacementPointer();
    DrawDebugSelectedUnitDestination();
}

APawn* ACommanderController::FindBattleUnitUnderCursor() const
{
    FHitResult hit;

    if (GetHitResultUnderCursor(ECC_Pawn, false, hit))
    {
        if (APawn* pawn = Cast<APawn>(hit.GetActor()))
        {
            if (pawn->FindComponentByClass<UUnitLogic>() != nullptr)
                return pawn;
        }
    }

    if (GetHitResultUnderCursor(ECC_Visibility, false, hit))
    {
        if (APawn* pawn = Cast<APawn>(hit.GetActor()))
        {
            if (pawn->FindComponentByClass<UUnitLogic>() != nullptr)
                return pawn;
        }
    }

    return nullptr;
}

void ACommanderController::SetDebugSelectedUnit(APawn* pawn)
{
    if (IsVarDebugUnitDestinationUnchecked() || m_debugSelectedUnit.Get() == pawn)
        return;

    if (APawn* previousPawn = m_debugSelectedUnit.Get())
        SetSetupUnitHighlighted(previousPawn, false);

    m_debugSelectedUnit = pawn;

    if (pawn != nullptr)
        SetSetupUnitHighlighted(pawn, true);
}

void ACommanderController::OnUnitDestroyed(AActor* actor, EGameSide, EADUnitType)
{
    if (actor == nullptr || actor != m_debugSelectedUnit.Get())
        return;

    // Overlay would stay on the pooled instance otherwise
    SetSetupUnitHighlighted(m_debugSelectedUnit.Get(), false);
    m_debugSelectedUnit.Reset();
}

void ACommanderController::TryDebugSelectUnitAtCursor()
{
    if (IsArmySetupActive())
        return;

    SetDebugSelectedUnit(FindBattleUnitUnderCursor());
}

void ACommanderController::DrawDebugSelectedUnitDestination() const
{
#if !UE_BUILD_SHIPPING
    if (IsVarDebugUnitDestinationUnchecked())
        return;

    const APawn* pawn = m_debugSelectedUnit.Get();
    if (pawn == nullptr)
        return;

    const UUnitLogic* logic = pawn->FindComponentByClass<UUnitLogic>();
    if (logic == nullptr)
        return;

    FVector destinationLocation = FVector::ZeroVector;
    if (!logic->TryGetNavigationGoalLocation(destinationLocation))
        return;

    const UWorld* world = GetWorld();
    if (world == nullptr)
        return;

    const FVector origin = GetUnitDebugOrigin(pawn);
    constexpr float lineThickness = 4.f;
    constexpr float sphereRadius = 80.f;
    constexpr int32 sphereSegments = 16;
    const FColor lineColor = FColor::Cyan;
    const FColor sphereColor = FColor::Yellow;

    DrawDebugLine(world, origin, destinationLocation, lineColor, false, -1.f, SDPG_Foreground, lineThickness);
    DrawDebugSphere(world, destinationLocation, sphereRadius, sphereSegments, sphereColor, false, -1.f, SDPG_Foreground, lineThickness);
#endif
}
