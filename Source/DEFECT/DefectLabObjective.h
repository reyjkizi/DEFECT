#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DefectLabObjective.generated.h"

class ADEFECTCharacter;
class ADefectTarget;
class ADefectDoor;
class ADefectPowerGrid;
class UBoxComponent;

UCLASS()
class DEFECT_API ADefectLabObjective : public AActor
{
    GENERATED_BODY()

public:
    ADefectLabObjective();
    virtual void Tick(float DeltaSeconds) override;
    virtual void BeginPlay() override;

    UFUNCTION(BlueprintPure, Category="Mission")
    float GetElapsedSeconds() const;

    UFUNCTION(BlueprintPure, Category="Mission")
    int32 GetCompletedCount() const;

    UFUNCTION(BlueprintPure, Category="Mission")
    FString GetObjectiveText(bool bRussian = false) const;

    UFUNCTION(BlueprintPure, Category="Mission")
    bool IsComplete() const { return bComplete; }

    const FString& GetMissionName() const { return MissionName; }

private:
    UPROPERTY(VisibleAnywhere, Category="Mission")
    TObjectPtr<UBoxComponent> ExitZone;

    UPROPERTY(EditInstanceOnly, Category="Mission")
    TObjectPtr<ADefectDoor> FirstGate;

    UPROPERTY(EditInstanceOnly, Category="Mission")
    FString FirstGateHint = TEXT("Open gate: terminal E or ally relay F");

    UPROPERTY(EditInstanceOnly, Category="Mission")
    TObjectPtr<ADefectTarget> ServicePanel;

    UPROPERTY(EditInstanceOnly, Category="Mission")
    TObjectPtr<ADefectPowerGrid> PowerGrid;

    UPROPERTY(EditInstanceOnly, Category="Mission")
    TObjectPtr<ADefectTarget> CoreTerminal;

    UPROPERTY(EditInstanceOnly, Category="Mission")
    TObjectPtr<ADefectDoor> FinalGate;

    UPROPERTY(EditInstanceOnly, Category="Mission")
    FString MissionName = TEXT("LAB TRIAL");

    UPROPERTY(VisibleInstanceOnly, Category="Mission")
    bool bComplete = false;

    float PriorSectorSeconds = 0.0f;
    float TrialStartSeconds = 0.0f;
    float CompletionSeconds = 0.0f;

    ADEFECTCharacter* GetPlayerCharacter() const;
    // A resolved encounter remains resolved even if the ally is later dismantled.
    bool bRobotResolved = false;
    void MarkRobotResolved();
    int32 CountHostileRobots() const;

    UFUNCTION()
    void MarkRobotDestroyed(AActor* DestroyedActor);
};
