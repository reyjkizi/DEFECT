#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DefectEnergyCell.generated.h"

class ADEFECTCharacter;
class UBoxComponent;
class UStaticMeshComponent;
class UStaticMesh;

UCLASS()
class DEFECT_API ADefectEnergyCell : public AActor
{
    GENERATED_BODY()

public:
    ADefectEnergyCell();
    virtual void Tick(float DeltaSeconds) override;

    bool TryCollect(ADEFECTCharacter* Character);

    UFUNCTION(BlueprintPure, Category="Energy")
    bool IsCollected() const { return bCollected; }

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, Category="Energy")
    TObjectPtr<UBoxComponent> PickupZone;

    UPROPERTY(VisibleAnywhere, Category="Energy")
    TObjectPtr<UStaticMeshComponent> CellMesh;
    UPROPERTY()
    TObjectPtr<UStaticMesh> CellModel;

    UPROPERTY(VisibleInstanceOnly, Category="Energy")
    bool bCollected = false;

    static constexpr float CellEnergy = 40.0f;
};
