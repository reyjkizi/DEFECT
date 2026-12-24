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
    int32 GetFollowSlot() const { return FollowSlot; }
    void SetFollowSlot(int32 Slot);
    FVector GetFollowGoal(const AActor& Leader) const;

protected:
    virtual void BeginPlay() override;

private:
    FVector PatrolOrigin = FVector::ZeroVector;
    bool bTowardPatrolEnd = true;
    int32 FollowSlot = 0;
    float RepathRemaining = 0.0f;
    TArray<FVector> FollowPath;
    int32 NextPathPoint = 1;
    bool bRecovering = false;
    FVector RecoveryWaypoint = FVector::ZeroVector;
    bool ChooseRecoveryWaypoint(const FHitResult& Hit, const FVector& Goal);
    void MoveToward(const FVector& Waypoint, const FVector& Goal, float DeltaSeconds);
};
