#pragma once

#include "CoreMinimal.h"
#include "DefectTarget.h"
#include "DefectScout.generated.h"

class UCameraComponent;

UCLASS()
class DEFECT_API ADefectScout : public ADefectTarget
{
    GENERATED_BODY()
public:
    ADefectScout();
    void MoveScout(float Right, float Forward, float DeltaSeconds);
    void LookScout(float Yaw, float Pitch);
    ADefectTarget* GetAimedPanel() const;

    UFUNCTION(BlueprintCallable, Category="Defect")
    bool TryActivatePanel();

    UCameraComponent* GetScoutCamera() const { return ScoutCamera; }

private:
    UPROPERTY(VisibleAnywhere, Category="Defect")
    TObjectPtr<UCameraComponent> ScoutCamera;
};
