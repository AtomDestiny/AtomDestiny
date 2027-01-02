#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "AtomDestiny/Gameplay/TrainingBoardElement.h"

#include "TrainingSetupWidget.generated.h"

class SWidget;
class UTexture2D;
struct FSlateBrush;

/**
 * Training army setup in the main menu: Rebels board on the left, Federation board on the right,
 * unit selection in the center. Start opens the Training map, where the placed units spawn on the grids.
 * The whole layout is built in code, no Blueprint is needed.
 */
UCLASS(Config = Game)
class ATOMDESTINY_API UTrainingSetupWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    /** Shows the setup screen for the first local player, boards are filled from the last setup of this session. */
    UFUNCTION(BlueprintCallable, Category = "Training", meta = (WorldContext = "worldContextObject"))
    static UTrainingSetupWidget* OpenTrainingSetup(UObject* worldContextObject);

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void ReleaseSlateResources(bool releaseChildren) override;

    // Must match the cell counts of the grids on the Training map (X cells = rows, Y cells = columns)
    UPROPERTY(Config, EditAnywhere, meta = (DisplayName = "Board rows", ClampMin = "1"))
    int32 m_boardRows = 16;

    UPROPERTY(Config, EditAnywhere, meta = (DisplayName = "Board columns", ClampMin = "1"))
    int32 m_boardColumns = 10;

    // Board height on screen (design resolution 1080p), cell size follows the number of rows
    UPROPERTY(Config, EditAnywhere, meta = (DisplayName = "Board height px", ClampMin = "100"))
    float m_boardHeightPx = 760.f;

    UPROPERTY(Config, EditAnywhere, meta = (DisplayName = "Training map"))
    FName m_trainingMapName = FName(TEXT("Training"));

private:
    TSharedRef<SWidget> BuildBoard(EGameSide side);
    TSharedRef<SWidget> BuildCell(EGameSide side, int32 row, int32 column);
    TSharedRef<SWidget> BuildUnitList();
    TSharedRef<SWidget> BuildUnitCard(EADUnitType type);

    void OnCellClicked(EGameSide side, int32 row, int32 column);
    void OnStartClicked();
    void OnClearClicked();
    void OnBackClicked();

    FLinearColor GetCellColor(EGameSide side, int32 row, int32 column) const;
    FText GetCellText(EGameSide side, int32 row, int32 column) const;
    bool HasUnitsOnBothSides() const;
    float GetCellSizePx() const;

    // Unit card icons: textures are kept from GC, brushes are referenced by the Slate images
    UPROPERTY(Transient)
    TArray<TObjectPtr<UTexture2D>> m_iconTextures;

    TArray<TSharedPtr<FSlateBrush>> m_iconBrushes;

    TArray<FTrainingBoardElement> m_board;
    TArray<EADUnitType> m_units;
    EADUnitType m_selectedUnit = EADUnitType::None;
};
