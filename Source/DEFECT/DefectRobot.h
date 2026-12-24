#pragma once

#include "CoreMinimal.h"
#include "DefectTarget.h"
#include "DefectRobot.generated.h"

class ADefectAllyRelay;

UCLASS()
class DEFECT_API ADefectRobot : public ADefectTarget
{
    GENERATED_BODY()

public:
    ADefectRobot();
    virtual void Tick(float DeltaSeconds) override;
    void AdvanceMovement(float DeltaSeconds, AActor* FollowTarget);
    virtual bool TryCapture() override;

    UFUNCTION(BlueprintPure, Category="Defect")
    bool IsHostile() const { return bHostile && !IsCaptured(); }
    UFUNCTION(BlueprintCallable, Category="Ally")
    bool SetHoldingPosition(bool bHold);

    UFUNCTION(BlueprintPure, Category="Ally")
    bool IsHoldingPosition() const { return bHoldingPosition; }

    UFUNCTION(BlueprintPure, Category="Ally")
    bool IsEngagingEnemy() const;

    UFUNCTION(BlueprintPure, Category="Ally")
    ADefectAllyRelay* GetAssignedRelay() const;

    int32 GetFollowSlot() const { return FollowSlot; }
    void SetFollowSlot(int32 Slot);
    FVector GetFollowGoal(const AActor& Leader) const;

protected:
    virtual void BeginPlay() override;
    virtual FLinearColor GetProtectedColor() const override;
    virtual bool AllowsDestructionByPulse() const override { return true; }

private:
    friend class ADefectAllyRelay;
    bool AssignRelay(ADefectAllyRelay* Relay);
    bool bHoldingPosition = false;
    TWeakObjectPtr<ADefectAllyRelay> AssignedRelay;
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Defect", meta=(AllowPrivateAccess="true"))
    bool bHostile = false;

    static constexpr float DetectRange = 600.0f;
    static constexpr float LoseRange = 950.0f;
    static constexpr float ContactRange = 135.0f;
    static constexpr float ContactDamage = 15.0f;
    static constexpr float ContactInterval = 1.25f;
    static constexpr float AllyEngageRange = 450.0f;
    static constexpr float AllyLeashRange = 650.0f;
    static constexpr int32 AllyContactDamage = 30;
    TWeakObjectPtr<AActor> CombatTarget;
    float AttackCooldown = 0.0f;
    AActor* SelectCombatTarget(AActor* Leader) const;
    void SetCombatTarget(AActor* Target);
    bool AttackInRange(AActor* Target);
    bool HasClearView(const AActor& Target) const;
    void ResetRoute();
    FVector PatrolOrigin = FVector::ZeroVector;
    bool bTowardPatrolEnd = true;
    int32 FollowSlot = 0;
    float RepathRemaining = 0.0f;
    TArray<FVector> FollowPath;
    int32 NextPathPoint = 1;
    bool bRecovering = false;
    TArray<FVector> RecoveryWaypoints;
    bool ChooseRecoveryRoute(const FHitResult& Hit, const FVector& Goal);
    void MoveToward(const FVector& Waypoint, const FVector& Goal, float DeltaSeconds);
};
