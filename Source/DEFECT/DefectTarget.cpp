#include "DefectTarget.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ADefectTarget::ADefectTarget()
{
    PrimaryActorTick.bCanEverTick = false;

    TargetMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TargetMesh"));
    SetRootComponent(TargetMesh);
    TargetMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    TargetMesh->SetRelativeScale3D(FVector(1.0, 0.8, 1.8));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded())
    {
        TargetMesh->SetStaticMesh(Cube.Object);
    }

    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (Material.Succeeded())
    {
        TargetMesh->SetMaterial(0, Material.Object);
    }
}

void ADefectTarget::ConfigureAppearance(UStaticMeshComponent* Component, UStaticMesh* Mesh, const FVector& RelativeScale)
{
    Component->SetupAttachment(TargetMesh);
    Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Component->SetGenerateOverlapEvents(false);
    Component->SetCanEverAffectNavigation(false);
    Component->SetRelativeScale3D(RelativeScale);
    if (!Mesh) return; // Keep the original visible cube if an art asset is missing.
    Component->SetStaticMesh(Mesh);
    if (Component->GetMaterialIndex(TEXT("M_DefectIndicator")) == INDEX_NONE) return;
    AppearanceMesh = Component;
    TargetMesh->SetVisibility(false, false);
    TargetMesh->SetHiddenInGame(true, false);
}

void ADefectTarget::BeginPlay()
{
    Super::BeginPlay();
    if (AppearanceMesh && AppearanceMesh->GetStaticMesh())
    {
        TargetMesh->SetVisibility(false, false);
        TargetMesh->SetHiddenInGame(true, false);
    }
    UpdateVisuals();
}

bool ADefectTarget::TryCapture()
{
    return CanBeCaptured() && CompleteCapture();
}

bool ADefectTarget::CompleteCapture()
{
    if (bIsCaptured) return false;

    bIsCaptured = true;
    UpdateVisuals();
    OnCaptured.Broadcast();
    return true;
}

void ADefectTarget::UpdateVisuals()
{
    // The original collision cube is still used by traces. Only the appearance's indicator changes color.
    UStaticMeshComponent* Visual = AppearanceMesh && AppearanceMesh->GetStaticMesh() ? AppearanceMesh.Get() : TargetMesh.Get();
    const int32 Slot = Visual == AppearanceMesh.Get() ? Visual->GetMaterialIndex(TEXT("M_DefectIndicator")) : 0;
    if (Slot == INDEX_NONE) return;
    UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Visual->GetMaterial(Slot));
    if (!Material) Material = Visual->CreateDynamicMaterialInstance(Slot);
    if (!Material) return;
    FLinearColor Color(0.85f, 0.04f, 0.03f);
    if (bIsCaptured) Color = FLinearColor(0.04f, 0.65f, 0.12f);
    else if (bScoutOnly || (AppearanceMesh && !bRequiresWeakening)) Color = FLinearColor(0.04f, 0.35f, 0.85f);
    else if (bRequiresWeakening) Color = CanBeCaptured() ? FLinearColor(1.0f, 0.35f, 0.02f) : GetProtectedColor();
    Material->SetVectorParameterValue(TEXT("Color"), Color);
}


bool ADefectTarget::ApplyWeakening()
{
    if (IsActorBeingDestroyed() || bIsCaptured || bScoutOnly || !bRequiresWeakening || Integrity <= 0 || (CanBeCaptured() && !AllowsDestructionByPulse()))
    {
        return false;
    }

    return ApplyIntegrityDamage(30);
}

bool ADefectTarget::ApplyIntegrityDamage(int32 Amount)
{
    if (Amount <= 0 || IsActorBeingDestroyed() || Integrity <= 0) return false;
    const int32 PreviousIntegrity = Integrity;
    Integrity = FMath::Max(Integrity - Amount, 0);
    if (Integrity == 0 && AllowsDestructionByPulse())
    {
        if (Destroy()) return true;
        Integrity = PreviousIntegrity;
        return false;
    }
    UpdateVisuals();
    return true;
}

bool ADefectTarget::CanBeCaptured() const
{
    return !IsActorBeingDestroyed() && Integrity > 0 && !bIsCaptured && !bScoutOnly && (!bRequiresWeakening || Integrity <= 40);
}
