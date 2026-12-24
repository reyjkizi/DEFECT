#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DefectHUD.generated.h"

UCLASS()
class DEFECT_API ADefectHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;
};

