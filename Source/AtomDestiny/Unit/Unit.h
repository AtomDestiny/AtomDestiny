#pragma once

///
/// All units in game.
/// Add new unit types here.
///
UENUM(BlueprintType)
enum class EADUnitType : uint8
{
    Shooter,
    Lancer,
    Hunter,
    Launcher,
    None
};

///
/// Unit match size.
/// Also, it uses at Battle mode, as Unit energy consumption.
///
UENUM(BlueprintType)
enum class EUnitSize : uint8
{
    Small = 0,
    Medium,
    Huge
};

///
/// Defines to unit what to do.
/// Means work for navigation.
///
UENUM(BlueprintType)
enum class EUnitBehaviour : uint8
{
    MoveToPoint,
    MoveToTransform,
    Standing
};

namespace AtomDestiny::Unit
{
    constexpr static double MinRandomScan = 0.020;
    constexpr static double MaxRandomScan = 0.180;

    inline uint32_t GetCellSize(const EUnitSize size)
    {
        switch (size)
        {
        case EUnitSize::Small:
            return 1;
        case EUnitSize::Medium:
            return 2;
        case EUnitSize::Huge:
            return 3;
        }

        return 0;
    }
} // namespace AtomDestiny::Unit
