#pragma once

#include "CoreMinimal.h"
#include "DefectTarget.h"
#include "DefectRobot.generated.h"

UCLASS()
class DEFECT_API ADefectRobot : public ADefectTarget
{
    GENERATED_BODY()

public:
    ADefectRobot();
    virtual void Tick(float DeltaSeconds) override;
    void AdvanceMovement(float DeltaSeconds, const AActor* FollowTarget);

protected:
    virtual void BeginPlay() override;

private:
    FVector PatrolOrigin = FVector::ZeroVector;
    bool bTowardPatrolEnd = true;
};
