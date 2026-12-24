#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DefectLabObjective.generated.h"

class ADEFECTCharacter;
class ADefectTarget;
class UBoxComponent;

UCLASS()
class DEFECT_API ADefectLabObjective : public AActor
{
    GENERATED_BODY()

public:
    ADefectLabObjective();
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintPure, Category="Mission")
    int32 GetCompletedCount() const;

    UFUNCTION(BlueprintPure, Category="Mission")
    FString GetObjectiveText() const;

    UFUNCTION(BlueprintPure, Category="Mission")
    bool IsComplete() const { return bComplete; }

private:
    UPROPERTY(VisibleAnywhere, Category="Mission")
    TObjectPtr<UBoxComponent> ExitZone;

    UPROPERTY(EditInstanceOnly, Category="Mission")
    TObjectPtr<ADefectTarget> Terminal;

    UPROPERTY(EditInstanceOnly, Category="Mission")
    TObjectPtr<ADefectTarget> ServicePanel;

    UPROPERTY(VisibleInstanceOnly, Category="Mission")
    bool bComplete = false;

    ADEFECTCharacter* GetPlayerCharacter() const;
    bool HasAlly() const;
};
