#include "DefectEnergyCell.h"
#include "DEFECTCharacter.h"
#include "DefectEnergyComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ADefectEnergyCell::ADefectEnergyCell()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.15f;
    PickupZone = CreateDefaultSubobject<UBoxComponent>(TEXT("PickupZone"));
    SetRootComponent(PickupZone);
    PickupZone->SetBoxExtent(FVector(60, 60, 110));
    PickupZone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PickupZone->SetCanEverAffectNavigation(false);

    CellMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CellMesh"));
    CellMesh->SetupAttachment(PickupZone);
    CellMesh->SetRelativeScale3D(FVector(0.32, 0.32, 0.48));
    CellMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CellMesh->SetCanEverAffectNavigation(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) CellMesh->SetStaticMesh(Cube.Object);
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (Material.Succeeded()) CellMesh->SetMaterial(0, Material.Object);
}

void ADefectEnergyCell::BeginPlay()
{
    Super::BeginPlay();
    if (UMaterialInstanceDynamic* Material = CellMesh->CreateDynamicMaterialInstance(0))
    {
        Material->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.05f, 0.95f, 0.55f));
    }
}

bool ADefectEnergyCell::TryCollect(ADEFECTCharacter* Character)
{
    if (bCollected || !IsValid(Character) || Character->GetWorld() != GetWorld() ||
        Character->IsDefeated() || Character->GetControlledScout() ||
        !PickupZone->Bounds.GetBox().IsInsideOrOn(Character->GetActorLocation())) return false;
    UDefectEnergyComponent* Energy = Character->GetImplantEnergy();
    if (!Energy || Energy->RestoreEnergy(CellEnergy) <= 0.0f) return false;

    bCollected = true;
    SetActorHiddenInGame(true);
    SetActorTickEnabled(false);
    return true;
}

void ADefectEnergyCell::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    TryCollect(Cast<ADEFECTCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)));
}
