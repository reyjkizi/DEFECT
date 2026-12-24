#pragma once

#include "CoreMinimal.h"
#include "DefectTarget.h"
#include "DefectTimedSwitch.generated.h"

UCLASS()
class DEFECT_API ADefectTimedSwitch : public ADefectTarget
{
    GENERATED_BODY()
public:
    ADefectTimedSwitch();
    virtual bool TryCapture() override;
    virtual bool CanBeCaptured() const override;
    virtual void Tick(float DeltaSeconds) override;
    bool IsInterferenceActive() const { return bInterferenceActive; }
    float GetRemainingTime() const { return RemainingTime; }

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(EditInstanceOnly, Category="Defect")
    TObjectPtr<AActor> Barrier;

    UPROPERTY(VisibleInstanceOnly, Category="Defect")
    bool bInterferenceActive = false;

    UPROPERTY(VisibleInstanceOnly, Category="Defect")
    float RemainingTime = 0.0f;
};
