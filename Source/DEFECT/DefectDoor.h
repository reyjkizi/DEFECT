#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DefectDoor.generated.h"

class ADefectTarget;
class UStaticMeshComponent;

DECLARE_MULTICAST_DELEGATE(FOnDefectDoorUnlocked);

UCLASS()
class DEFECT_API ADefectDoor : public AActor
{
    GENERATED_BODY()

public:
    ADefectDoor();
    FOnDefectDoorUnlocked OnUnlocked;
    virtual void Tick(float DeltaSeconds) override;
    bool IsOpen() const { return bOpen; }

    UFUNCTION(BlueprintPure, Category="Defect")
    bool IsUnlocked() const { return bOpen || bOpening; }

    void Open();

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
    TObjectPtr<UStaticMeshComponent> DoorMesh;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Defect", meta=(AllowPrivateAccess="true"))
    TObjectPtr<ADefectTarget> Terminal;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Defect", meta=(AllowPrivateAccess="true"))
    bool bOpen = false;

    bool bOpening = false;
    float Progress = 0.0f;
    FVector ClosedLocation;
};
