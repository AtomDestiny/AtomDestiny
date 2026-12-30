#pragma once

#include "RocketBase.h"

#include "ScatterRocket.generated.h"

///
/// Represents "Scattered" rocket.
/// Current rocket will lock the scattered target point after launch.
///
UCLASS(ClassGroup=(AtomDestiny), meta=(BlueprintSpawnableComponent))
class ATOMDESTINY_API AScatterRocket : public ARocketBase
{
    GENERATED_BODY()

public:
    explicit AScatterRocket(const FObjectInitializer& objectInitializer = FObjectInitializer::Get());

protected:
    void Launch() override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (DisplayName = "Random scatter radius to target"))
    double m_scatter = 200.0;
};
