#include "UI/TrainingSetupWidget.h"

#include "AtomDestiny/Gameplay/AtomDestinyGameInstance.h"
#include "AtomDestiny/Gameplay/SideStorage.h"
#include "AtomDestiny/Gameplay/UnitCatalog.h"
#include "AtomDestiny/Gameplay/UnitStorage.h"

#include <Engine/Texture2D.h>
#include <Kismet/GameplayStatics.h>
#include <Styling/CoreStyle.h>
#include <Widgets/Images/SImage.h>
#include <Widgets/Input/SButton.h>
#include <Widgets/Layout/SBorder.h>
#include <Widgets/Layout/SBox.h>
#include <Widgets/Layout/SScrollBox.h>
#include <Widgets/Layout/SUniformGridPanel.h>
#include <Widgets/SBoxPanel.h>
#include <Widgets/SOverlay.h>
#include <Widgets/Text/STextBlock.h>

namespace
{
    constexpr float CellPaddingPx = 1.f;

    constexpr int32 UnitColumns = 2;
    constexpr float UnitCardWidthPx = 140.f;
    constexpr float UnitCardHeightPx = 180.f;
    constexpr float UnitListMaxHeightPx = 400.f;

    TWeakObjectPtr<UTrainingSetupWidget> OpenedSetupWidget;

    const FSlateBrush* WhiteBrush()
    {
        return FCoreStyle::Get().GetBrush("WhiteBrush");
    }

    const FButtonStyle& NoBorderButtonStyle()
    {
        return FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
    }

    FSlateFontInfo Font(const int32 size)
    {
        return FCoreStyle::GetDefaultFontStyle("Bold", size);
    }

    int32 GetUnitCellSize(const EADUnitType type)
    {
        const TOptional<FUnitInfo> info = AtomDestiny::UnitStorage::Instance().GetInfo(type);
        return info.IsSet() ? FMath::Clamp(info->cellSize, 1, 3) : 1;
    }

    // Plain colored button: click area with a flat background and a caption
    TSharedRef<SWidget> MakeTextButton(const TAttribute<FText>& text, const TAttribute<FSlateColor>& color,
        const TAttribute<bool>& enabled, FOnClicked onClicked)
    {
        return SNew(SBox)
            .HeightOverride(56.f)
            [
                SNew(SButton)
                .ButtonStyle(&NoBorderButtonStyle())
                .IsEnabled(enabled)
                .OnClicked(onClicked)
                [
                    SNew(SBorder)
                    .BorderImage(WhiteBrush())
                    .BorderBackgroundColor(color)
                    .HAlign(HAlign_Center)
                    .VAlign(VAlign_Center)
                    [
                        SNew(STextBlock)
                        .Font(Font(18))
                        .ColorAndOpacity(FLinearColor::White)
                        .Text(text)
                    ]
                ]
            ];
    }
}

UTrainingSetupWidget* UTrainingSetupWidget::OpenTrainingSetup(UObject* worldContextObject)
{
    if (OpenedSetupWidget.IsValid() && OpenedSetupWidget->IsInViewport())
        return OpenedSetupWidget.Get();

    APlayerController* playerController = UGameplayStatics::GetPlayerController(worldContextObject, 0);
    if (playerController == nullptr)
        return nullptr;

    if (UAtomDestinyGameInstance* gameInstance = Cast<UAtomDestinyGameInstance>(playerController->GetGameInstance()))
        gameInstance->SetTrainingBoardBattle(false);

    UTrainingSetupWidget* widget = CreateWidget<UTrainingSetupWidget>(playerController, StaticClass());
    if (widget == nullptr)
        return nullptr;

    widget->AddToViewport(10);
    OpenedSetupWidget = widget;

    FInputModeUIOnly inputMode;
    inputMode.SetWidgetToFocus(widget->TakeWidget());
    inputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    playerController->SetInputMode(inputMode);
    playerController->SetShowMouseCursor(true);

    return widget;
}

TSharedRef<SWidget> UTrainingSetupWidget::RebuildWidget()
{
    AtomDestiny::EnsureUnitCatalogLoaded();

    m_units = AtomDestiny::UnitStorage::Instance().GetUnits();
    m_units.Sort();

    if (m_selectedUnit == EADUnitType::None && m_units.Num() > 0)
        m_selectedUnit = m_units[0];

    if (const UAtomDestinyGameInstance* gameInstance = Cast<UAtomDestinyGameInstance>(GetGameInstance()))
    {
        // Drop units which do not fit anymore (board size changed in config)
        m_board = gameInstance->GetTrainingBoard().FilterByPredicate([this](const FTrainingBoardElement& element)
        {
            return element.row >= 0 && element.column >= 0 &&
                element.row + element.size <= m_boardRows && element.column + element.size <= m_boardColumns;
        });
    }

    return SNew(SOverlay)
        + SOverlay::Slot()
        [
            SNew(SImage)
            .Image(WhiteBrush())
            .ColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.95f))
        ]
        + SOverlay::Slot()
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot()
            .AutoWidth()
            .VAlign(VAlign_Center)
            [
                BuildBoard(EGameSide::Rebels)
            ]
            + SHorizontalBox::Slot()
            .AutoWidth()
            .VAlign(VAlign_Center)
            .Padding(48.f, 0.f)
            [
                SNew(SBox)
                .WidthOverride(320.f)
                [
                    BuildUnitList()
                ]
            ]
            + SHorizontalBox::Slot()
            .AutoWidth()
            .VAlign(VAlign_Center)
            [
                BuildBoard(EGameSide::Federation)
            ]
        ];
}

void UTrainingSetupWidget::ReleaseSlateResources(const bool releaseChildren)
{
    Super::ReleaseSlateResources(releaseChildren);

    m_iconBrushes.Empty();
    m_iconTextures.Empty();
}

TSharedRef<SWidget> UTrainingSetupWidget::BuildBoard(const EGameSide side)
{
    const TSharedRef<SUniformGridPanel> grid = SNew(SUniformGridPanel).SlotPadding(FMargin(CellPaddingPx));

    for (int32 row = 0; row < m_boardRows; ++row)
    {
        for (int32 column = 0; column < m_boardColumns; ++column)
        {
            grid->AddSlot(column, row)
            [
                BuildCell(side, row, column)
            ];
        }
    }

    const AtomDestiny::SideStorage& sides = AtomDestiny::SideStorage::Instance();

    return SNew(SVerticalBox)
        + SVerticalBox::Slot()
        .AutoHeight()
        .HAlign(HAlign_Center)
        .Padding(0.f, 0.f, 0.f, 12.f)
        [
            SNew(STextBlock)
            .Font(Font(24))
            .ColorAndOpacity(FLinearColor::White)
            .Text(sides.GetDisplayName(side))
        ]
        + SVerticalBox::Slot()
        .AutoHeight()
        [
            SNew(SBorder)
            .BorderImage(WhiteBrush())
            .BorderBackgroundColor(sides.GetTeamColor(side))
            .Padding(4.f)
            [
                grid
            ]
        ];
}

TSharedRef<SWidget> UTrainingSetupWidget::BuildCell(const EGameSide side, const int32 row, const int32 column)
{
    const float cellSizePx = GetCellSizePx();

    return SNew(SBox)
        .WidthOverride(cellSizePx)
        .HeightOverride(cellSizePx)
        [
            SNew(SButton)
            .ButtonStyle(&NoBorderButtonStyle())
            .ContentPadding(0.f)
            .OnClicked_Lambda([this, side, row, column]()
            {
                OnCellClicked(side, row, column);
                return FReply::Handled();
            })
            [
                SNew(SBorder)
                .BorderImage(WhiteBrush())
                .BorderBackgroundColor_Lambda([this, side, row, column]()
                {
                    return FSlateColor(GetCellColor(side, row, column));
                })
                .HAlign(HAlign_Center)
                .VAlign(VAlign_Center)
                [
                    SNew(STextBlock)
                    .Font(Font(FMath::Max(8, FMath::RoundToInt(cellSizePx * 0.4f))))
                    .ColorAndOpacity(FLinearColor::White)
                    .Text_Lambda([this, side, row, column]()
                    {
                        return GetCellText(side, row, column);
                    })
                ]
            ]
        ];
}

TSharedRef<SWidget> UTrainingSetupWidget::BuildUnitList()
{
    const TSharedRef<SVerticalBox> box = SNew(SVerticalBox);

    box->AddSlot()
    .AutoHeight()
    .HAlign(HAlign_Center)
    .Padding(0.f, 0.f, 0.f, 16.f)
    [
        SNew(STextBlock)
        .Font(Font(28))
        .ColorAndOpacity(FLinearColor::White)
        .Text(NSLOCTEXT("AtomDestiny", "TrainingSetupTitle", "Training"))
    ];

    // Scrollable grid of unit icons, like the unit scroll of the Unity version
    const TSharedRef<SUniformGridPanel> cards = SNew(SUniformGridPanel).SlotPadding(FMargin(6.f));

    for (int32 index = 0; index < m_units.Num(); ++index)
    {
        cards->AddSlot(index % UnitColumns, index / UnitColumns)
        [
            BuildUnitCard(m_units[index])
        ];
    }

    box->AddSlot()
    .AutoHeight()
    [
        SNew(SBox)
        .MaxDesiredHeight(UnitListMaxHeightPx)
        [
            SNew(SScrollBox)
            + SScrollBox::Slot()
            .HAlign(HAlign_Center)
            [
                cards
            ]
        ]
    ];

    const FLinearColor buttonColor(0.15f, 0.15f, 0.15f, 1.f);

    box->AddSlot()
    .AutoHeight()
    .Padding(0.f, 32.f, 0.f, 4.f)
    [
        MakeTextButton(NSLOCTEXT("AtomDestiny", "TrainingSetupStart", "Start"),
            TAttribute<FSlateColor>::CreateLambda([this]()
            {
                return FSlateColor(HasUnitsOnBothSides() ? FLinearColor(0.1f, 0.5f, 0.1f, 1.f) : FLinearColor(0.2f, 0.2f, 0.2f, 0.5f));
            }),
            TAttribute<bool>::CreateLambda([this]() { return HasUnitsOnBothSides(); }),
            FOnClicked::CreateLambda([this]()
            {
                OnStartClicked();
                return FReply::Handled();
            }))
    ];

    box->AddSlot()
    .AutoHeight()
    .Padding(0.f, 4.f)
    [
        MakeTextButton(NSLOCTEXT("AtomDestiny", "TrainingSetupClear", "Clear"), FSlateColor(buttonColor), true,
            FOnClicked::CreateLambda([this]()
            {
                OnClearClicked();
                return FReply::Handled();
            }))
    ];

    box->AddSlot()
    .AutoHeight()
    .Padding(0.f, 4.f)
    [
        MakeTextButton(NSLOCTEXT("AtomDestiny", "TrainingSetupBack", "Back"), FSlateColor(buttonColor), true,
            FOnClicked::CreateLambda([this]()
            {
                OnBackClicked();
                return FReply::Handled();
            }))
    ];

    return box;
}

TSharedRef<SWidget> UTrainingSetupWidget::BuildUnitCard(const EADUnitType type)
{
    const AtomDestiny::UnitStorage& storage = AtomDestiny::UnitStorage::Instance();

    // Brush keeps the texture alive on the Slate side, m_iconTextures keeps it alive for GC
    TSharedPtr<FSlateBrush> iconBrush;
    if (const TOptional<FUnitInfo> info = storage.GetInfo(type); info.IsSet())
    {
        if (UTexture2D* texture = info->icon.LoadSynchronous())
        {
            m_iconTextures.Add(texture);

            iconBrush = MakeShared<FSlateBrush>();
            iconBrush->SetResourceObject(texture);
            iconBrush->ImageSize = FVector2D(texture->GetSizeX(), texture->GetSizeY());
            m_iconBrushes.Add(iconBrush);
        }
    }

    const FText sizeText = FText::Format(NSLOCTEXT("AtomDestiny", "TrainingSetupUnitSize", "{0}x{0}"), GetUnitCellSize(type));

    return SNew(SBox)
        .WidthOverride(UnitCardWidthPx)
        .HeightOverride(UnitCardHeightPx)
        .RenderTransformPivot(FVector2D(0.5f, 0.5f))
        .RenderTransform_Lambda([this, type]()
        {
            // Selected card grows a bit, as the selected icon in the Unity scroll
            return TOptional<FSlateRenderTransform>(FSlateRenderTransform(m_selectedUnit == type ? 1.08f : 1.f));
        })
        [
            SNew(SButton)
            .ButtonStyle(&NoBorderButtonStyle())
            .ContentPadding(0.f)
            .OnClicked_Lambda([this, type]()
            {
                m_selectedUnit = type;
                return FReply::Handled();
            })
            [
                SNew(SBorder)
                .BorderImage(WhiteBrush())
                .Padding(3.f)
                .BorderBackgroundColor_Lambda([this, type]()
                {
                    // Same selection colors as the unit cards on the Training map
                    return FSlateColor(m_selectedUnit == type ? FLinearColor::Yellow : FLinearColor::Gray);
                })
                [
                    SNew(SBorder)
                    .BorderImage(WhiteBrush())
                    .BorderBackgroundColor(FLinearColor(0.35f, 0.35f, 0.35f, 1.f))
                    .Padding(0.f)
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot()
                        .AutoHeight()
                        .HAlign(HAlign_Center)
                        .Padding(0.f, 4.f)
                        [
                            SNew(STextBlock)
                            .Font(Font(16))
                            .ColorAndOpacity(FLinearColor::Black)
                            .Text(storage.GetDisplayName(type))
                        ]
                        + SVerticalBox::Slot()
                        .FillHeight(1.f)
                        [
                            SNew(SOverlay)
                            + SOverlay::Slot()
                            [
                                SNew(SImage)
                                .Image(iconBrush.IsValid() ? iconBrush.Get() : WhiteBrush())
                                .ColorAndOpacity(iconBrush.IsValid() ? FLinearColor::White : FLinearColor::Transparent)
                            ]
                            + SOverlay::Slot()
                            .HAlign(HAlign_Right)
                            .VAlign(VAlign_Bottom)
                            .Padding(4.f)
                            [
                                SNew(SBorder)
                                .BorderImage(WhiteBrush())
                                .BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.7f))
                                .Padding(FMargin(6.f, 2.f))
                                [
                                    SNew(STextBlock)
                                    .Font(Font(14))
                                    .ColorAndOpacity(FLinearColor::White)
                                    .Text(sizeText)
                                ]
                            ]
                        ]
                    ]
                ]
            ]
        ];
}

void UTrainingSetupWidget::OnCellClicked(const EGameSide side, const int32 row, const int32 column)
{
    // Click on a unit removes the whole unit, click on a free cell places the selected one
    if (const int32 index = AtomDestiny::TrainingBoard::FindElementAt(m_board, side, row, column); index != INDEX_NONE)
    {
        m_board.RemoveAt(index);
        return;
    }

    if (m_selectedUnit == EADUnitType::None)
        return;

    const int32 size = GetUnitCellSize(m_selectedUnit);

    FIntPoint anchor;
    if (!AtomDestiny::TrainingBoard::FindPlacementAnchor(m_board, side, m_boardRows, m_boardColumns, row, column, size, anchor))
        return;

    FTrainingBoardElement element;
    element.unitType = m_selectedUnit;
    element.side = side;
    element.row = anchor.Y;
    element.column = anchor.X;
    element.size = size;

    m_board.Add(element);
}

void UTrainingSetupWidget::OnStartClicked()
{
    if (!HasUnitsOnBothSides())
        return;

    if (UAtomDestinyGameInstance* gameInstance = Cast<UAtomDestinyGameInstance>(GetGameInstance()))
    {
        gameInstance->SetTrainingBoard(m_board);
        gameInstance->SetTrainingBoardBattle(true);
    }

    UGameplayStatics::OpenLevel(this, m_trainingMapName);
}

void UTrainingSetupWidget::OnClearClicked()
{
    m_board.Empty();
}

void UTrainingSetupWidget::OnBackClicked()
{
    // Keep the layout for the next opening in this session
    if (UAtomDestinyGameInstance* gameInstance = Cast<UAtomDestinyGameInstance>(GetGameInstance()))
        gameInstance->SetTrainingBoard(m_board);

    if (APlayerController* playerController = GetOwningPlayer())
    {
        FInputModeGameAndUI inputMode;
        inputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        playerController->SetInputMode(inputMode);
    }

    RemoveFromParent();
}

FLinearColor UTrainingSetupWidget::GetCellColor(const EGameSide side, const int32 row, const int32 column) const
{
    const FLinearColor teamColor = AtomDestiny::SideStorage::Instance().GetTeamColor(side);

    // Occupied cells are a light team color, so a 2x2 or 3x3 unit reads as one square
    if (AtomDestiny::TrainingBoard::FindElementAt(m_board, side, row, column) != INDEX_NONE)
        return FLinearColor::LerpUsingHSV(teamColor, FLinearColor::White, 0.45f);

    return teamColor * FLinearColor(0.25f, 0.25f, 0.25f, 1.f);
}

FText UTrainingSetupWidget::GetCellText(const EGameSide side, const int32 row, const int32 column) const
{
    const int32 index = AtomDestiny::TrainingBoard::FindElementAt(m_board, side, row, column);
    if (index == INDEX_NONE)
        return FText::GetEmpty();

    // Caption only in the top-left cell, the rest of the square is just colored
    const FTrainingBoardElement& element = m_board[index];
    if (element.row != row || element.column != column)
        return FText::GetEmpty();

    const FString name = AtomDestiny::UnitStorage::Instance().GetDisplayName(element.unitType).ToString();
    return FText::FromString(name.Left(1));
}

float UTrainingSetupWidget::GetCellSizePx() const
{
    return m_boardHeightPx / FMath::Max(1, m_boardRows) - 2.f * CellPaddingPx;
}

bool UTrainingSetupWidget::HasUnitsOnBothSides() const
{
    const auto hasSide = [this](const EGameSide side)
    {
        return m_board.ContainsByPredicate([side](const FTrainingBoardElement& element) { return element.side == side; });
    };

    return hasSide(EGameSide::Rebels) && hasSide(EGameSide::Federation);
}
