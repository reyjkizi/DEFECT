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

void ADefectTarget::BeginPlay()
{
    Super::BeginPlay();
    UpdateVisuals();
}

bool ADefectTarget::TryCapture()
{
    if (!CanBeCaptured())
    {
        return false;
    }

    bIsCaptured = true;
    UpdateVisuals();
    OnCaptured.Broadcast();
    return true;
}

void ADefectTarget::UpdateVisuals()
{
    // Each target needs its own material instance, otherwise one capture could recolor all targets.
    if (UMaterialInstanceDynamic* Material = TargetMesh->CreateDynamicMaterialInstance(0))
    {
        FLinearColor Color(0.85f, 0.04f, 0.03f);
        if (bIsCaptured) Color = FLinearColor(0.04f, 0.65f, 0.12f);
        else if (bRequiresWeakening)
        {
            Color = CanBeCaptured() ? FLinearColor(1.0f, 0.35f, 0.02f) : FLinearColor(0.45f, 0.06f, 0.7f);
        }
        Material->SetVectorParameterValue(TEXT("Color"), Color);
    }
}


bool ADefectTarget::ApplyWeakening()
{
    if (bIsCaptured || !bRequiresWeakening || CanBeCaptured())
    {
        return false;
    }

    Integrity = FMath::Max(Integrity - 30, 0);
    UpdateVisuals();
    return true;
}

bool ADefectTarget::CanBeCaptured() const
{
    return !bIsCaptured && (!bRequiresWeakening || Integrity <= 40);
}