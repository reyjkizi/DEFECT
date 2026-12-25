#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DefectTarget.generated.h"

class UStaticMeshComponent;
class UStaticMesh;

DECLARE_MULTICAST_DELEGATE(FOnDefectCaptured);

UCLASS()
class DEFECT_API ADefectTarget : public AActor
{
    GENERATED_BODY()

public:
    ADefectTarget();

    FOnDefectCaptured OnCaptured;

    UFUNCTION(BlueprintCallable, Category = "Defect")
    virtual bool TryCapture();

    UFUNCTION(BlueprintCallable, Category="Defect")
    bool ApplyWeakening();
    virtual bool CanBeCaptured() const;
    bool IsCaptured() const { return bIsCaptured; }
    bool RequiresWeakening() const { return bRequiresWeakening; }
    bool IsScoutOnly() const { return bScoutOnly; }
    int32 GetIntegrity() const { return Integrity; }

protected:
    virtual void BeginPlay() override;
    bool ApplyIntegrityDamage(int32 Amount);
    void ConfigureAppearance(UStaticMeshComponent* Component, UStaticMesh* Mesh, const FVector& RelativeScale);
    UStaticMeshComponent* GetAppearanceMesh() const { return AppearanceMesh; }
    void SetIndicatorColor(const FLinearColor& Color);
    virtual bool AllowsDestructionByPulse() const { return false; }
    virtual FLinearColor GetProtectedColor() const { return FLinearColor(0.45f, 0.06f, 0.7f); }

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Defect", meta = (AllowPrivateAccess = "true"))
    bool bRequiresWeakening = false;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Defect")
    bool bScoutOnly = false;

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UStaticMeshComponent> TargetMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
    TObjectPtr<UStaticMeshComponent> AppearanceMesh;

    // Hard references keep procedural art included in packaged builds.
    UPROPERTY()
    TObjectPtr<UStaticMesh> TerminalModel;
    UPROPERTY()
    TObjectPtr<UStaticMesh> ServicePanelModel;
    UPROPERTY()
    TObjectPtr<UStaticMesh> FieldSwitchModel;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Defect", meta = (AllowPrivateAccess = "true"))
    bool bIsCaptured = false;


    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Defect", meta = (AllowPrivateAccess = "true"))
    int32 Integrity = 100;

    friend class ADefectScout;
    bool CompleteCapture();
    void UpdateVisuals();
};

