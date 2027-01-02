#pragma once

#include "Engine/GameInstance.h"
#include "AtomDestiny/Gameplay/TacticsLayoutElement.h"
#include "AtomDestiny/Gameplay/TrainingBoardElement.h"

#include "AtomDestinyGameInstance.generated.h"

///
/// Startup module: copies the Unit Catalog into UnitStorage
/// so any map (including Training) can build unit cards.
///
UCLASS()
class ATOMDESTINY_API UAtomDestinyGameInstance : public UGameInstance
{
    GENERATED_BODY()

public:
    virtual void Init() override;

    void SaveTacticsLayout(const TArray<FTacticsLayoutElement>& layout);

    const TArray<FTacticsLayoutElement>& GetTacticsLayout() const { return m_tacticsLayout; }

    bool HasSavedTacticsLayout() const { return m_tacticsLayout.Num() > 0; }

    // Training setup boards from the main menu, kept for the whole session
    void SetTrainingBoard(const TArray<FTrainingBoardElement>& board) { m_trainingBoard = board; }
    const TArray<FTrainingBoardElement>& GetTrainingBoard() const { return m_trainingBoard; }

    // True when Training was opened from the setup boards: spawn the board units and start the battle at once
    void SetTrainingBoardBattle(bool boardBattle) { m_trainingBoardBattle = boardBattle; }
    bool IsTrainingBoardBattle() const { return m_trainingBoardBattle; }

private:
    UPROPERTY()
    TArray<FTacticsLayoutElement> m_tacticsLayout;

    UPROPERTY()
    TArray<FTrainingBoardElement> m_trainingBoard;

    bool m_trainingBoardBattle = false;
};
