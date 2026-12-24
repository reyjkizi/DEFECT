#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DefectPowerGrid.generated.h"

class ADefectTarget;
class ADefectDoor;

UCLASS()
class DEFECT_API ADefectPowerGrid : public AActor
{
    GENERATED_BODY()

public:
    ADefectPowerGrid();

    UFUNCTION(BlueprintPure, Category="Power")
    int32 GetPoweredCount() const;

    UFUNCTION(BlueprintPure, Category="Power")
    bool IsPowered() const { return GetPoweredCount() == 2; }

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(EditInstanceOnly, Category="Power")
    TObjectPtr<ADefectTarget> NodeA;

    UPROPERTY(EditInstanceOnly, Category="Power")
    TObjectPtr<ADefectTarget> NodeB;

    UPROPERTY(EditInstanceOnly, Category="Power")
    TObjectPtr<ADefectDoor> Door;

    bool HasValidLinks() const;
    void UpdatePower();
};
