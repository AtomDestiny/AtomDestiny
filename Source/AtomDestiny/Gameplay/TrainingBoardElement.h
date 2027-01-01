#pragma once

#include "AtomDestiny/AtomDestiny.h"
#include "AtomDestiny/Unit/Unit.h"

#include "TrainingBoardElement.generated.h"

///
/// One unit placed on the training setup board in the main menu.
/// The unit occupies size x size cells, (row, column) is its top-left cell.
/// Row 0 is the top of the board (far edge of the grid), column 0 is the left edge.
///
USTRUCT(BlueprintType)
struct FTrainingBoardElement
{
    GENERATED_BODY()

    UPROPERTY()
    EADUnitType unitType = EADUnitType::None;

    UPROPERTY()
    EGameSide side = EGameSide::None;

    UPROPERTY()
    int32 row = 0;

    UPROPERTY()
    int32 column = 0;

    UPROPERTY()
    int32 size = 1;

    bool Contains(const int32 cellRow, const int32 cellColumn) const
    {
        return cellRow >= row && cellRow < row + size && cellColumn >= column && cellColumn < column + size;
    }
};

namespace AtomDestiny::TrainingBoard
{
    /** Index of the element of the side that occupies the cell, INDEX_NONE if the cell is free. */
    int32 FindElementAt(const TArray<FTrainingBoardElement>& board, EGameSide side, int32 row, int32 column);

    /**
     * Top-left cell for a unit of the given size placed by a click on (clickRow, clickColumn).
     * The square always contains the clicked cell, the most centered free position wins,
     * so big units move inward at the board edges. Returns false if there is no room.
     */
    bool FindPlacementAnchor(const TArray<FTrainingBoardElement>& board, EGameSide side, int32 rows, int32 columns,
        int32 clickRow, int32 clickColumn, int32 size, FIntPoint& outAnchor);
}
