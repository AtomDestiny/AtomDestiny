#include "TrainingBoardElement.h"

namespace AtomDestiny::TrainingBoard
{
    namespace
    {
        bool IsAreaFree(const TArray<FTrainingBoardElement>& board, const EGameSide side, const int32 row, const int32 column, const int32 size)
        {
            for (const FTrainingBoardElement& element : board)
            {
                if (element.side != side)
                    continue;

                const bool overlaps = row < element.row + element.size && element.row < row + size &&
                    column < element.column + element.size && element.column < column + size;

                if (overlaps)
                    return false;
            }

            return true;
        }
    }

    int32 FindElementAt(const TArray<FTrainingBoardElement>& board, const EGameSide side, const int32 row, const int32 column)
    {
        return board.IndexOfByPredicate([side, row, column](const FTrainingBoardElement& element)
        {
            return element.side == side && element.Contains(row, column);
        });
    }

    bool FindPlacementAnchor(const TArray<FTrainingBoardElement>& board, const EGameSide side, const int32 rows, const int32 columns,
        const int32 clickRow, const int32 clickColumn, const int32 size, FIntPoint& outAnchor)
    {
        if (size < 1 || size > rows || size > columns)
            return false;

        // Doubled coordinates keep the distance between square center and clicked cell integer
        int32 bestDistance = TNumericLimits<int32>::Max();
        bool found = false;

        for (int32 row = clickRow - size + 1; row <= clickRow; ++row)
        {
            for (int32 column = clickColumn - size + 1; column <= clickColumn; ++column)
            {
                if (row < 0 || column < 0 || row + size > rows || column + size > columns)
                    continue;

                if (!IsAreaFree(board, side, row, column, size))
                    continue;

                const int32 distance = FMath::Square(2 * row + size - 1 - 2 * clickRow) + FMath::Square(2 * column + size - 1 - 2 * clickColumn);
                if (distance < bestDistance)
                {
                    bestDistance = distance;
                    outAnchor = FIntPoint(column, row);
                    found = true;
                }
            }
        }

        return found;
    }
}
