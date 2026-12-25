#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DefectAllyRelay.generated.h"

class ADefectDoor;
class ADefectRobot;
class UDefectEnergyComponent;
class UStaticMeshComponent;
class UStaticMesh;

UCLASS()
class DEFECT_API ADefectAllyRelay : public AActor
{
    GENERATED_BODY()

public:
    ADefectAllyRelay();
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintCallable, Category="Relay")
    bool AssignRobot(ADefectRobot* Robot);

    UFUNCTION(BlueprintPure, Category="Relay")
    bool HasAssignment() const;

    UFUNCTION(BlueprintPure, Category="Relay")
    bool IsActivated() const { return bActivated; }

    bool TryEmergencyOverride(UDefectEnergyComponent* Energy);
    bool TryManualOverride(UDefectEnergyComponent* Energy);
    bool IsLinkedDoorUnlocked() const;

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, Category="Relay")
    TObjectPtr<UStaticMeshComponent> RelayMesh;
    UPROPERTY()
    TObjectPtr<UStaticMesh> RelayModel;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> RelayAppearance;

    UPROPERTY(EditInstanceOnly, Category="Relay")
    TObjectPtr<ADefectDoor> Door;

    UPROPERTY(VisibleInstanceOnly, Category="Relay")
    bool bActivated = false;

    TWeakObjectPtr<ADefectRobot> AssignedRobot;
    void ActivateRelay();
    void HandleDoorUnlocked();
    void UpdateVisuals();
};
