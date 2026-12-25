#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DefectEnergyComponent.generated.h"

class ADefectTarget;
class ADefectRobot;

UCLASS(ClassGroup=(Defect), meta=(BlueprintSpawnableComponent))
class DEFECT_API UDefectEnergyComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UDefectEnergyComponent();
    bool CanCapture() const;
    bool TrySpendOperation();
    UFUNCTION(BlueprintPure, Category="Defect")
    int32 GetAllyCount() const;
    bool OwnsAlly(const ADefectRobot* Robot) const;
    ADefectRobot* FindNearestAlly(const FVector& Location) const;
    void RecallAllies();

    UFUNCTION(BlueprintCallable, Category="Defect")
    bool ReleaseAlly(ADefectRobot* Robot);
    int32 GetMaxAllies() const { return MaxAllies; }
    UFUNCTION(BlueprintCallable, Category="Defect")
    bool TryCapture(ADefectTarget* Target);
    UFUNCTION(BlueprintCallable, Category="Defect")
    float RestoreEnergy(float Amount);
    void AdvanceTime(float DeltaSeconds);
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    UFUNCTION(BlueprintPure, Category="Defect")
    float GetEnergy() const { return CurrentEnergy; }
    float GetMaxEnergy() const { return MaxEnergy; }
    float GetCooldownRemaining() const { return CooldownRemaining; }
    float GetRegenDelayRemaining() const { return RegenDelayRemaining; }
    void RestoreTravelState(float Energy, float Cooldown, float RegenDelaySeconds);

private:
    static constexpr int32 MaxAllies = 2;
    static constexpr float MaxEnergy = 100.0f;
    static constexpr float CaptureCost = 40.0f;
    static constexpr float CooldownDuration = 2.0f;
    static constexpr float RegenDelay = 3.0f;
    static constexpr float RegenRate = 10.0f;

    TArray<TWeakObjectPtr<ADefectRobot>> CapturedAllies;

    void ConsumeOperationCost();
    float CurrentEnergy = MaxEnergy;
    float CooldownRemaining = 0.0f;
    float RegenDelayRemaining = 0.0f;
};

