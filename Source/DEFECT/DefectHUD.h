#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DefectHUD.generated.h"

class ADefectLabObjective;

UCLASS()
class DEFECT_API ADefectHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;

private:
    TWeakObjectPtr<ADefectLabObjective> Mission;
};

