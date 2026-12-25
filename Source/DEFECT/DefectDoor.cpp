#include "DefectDoor.h"
#include "DefectGameInstance.h"
#include "DefectTarget.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "DEFECT.h"

ADefectDoor::ADefectDoor()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
    SetRootComponent(DoorMesh);
    DoorMesh->SetMobility(EComponentMobility::Movable);
    DoorMesh->SetCanEverAffectNavigation(true);
    DoorMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    DoorMesh->SetRelativeScale3D(FVector(1.0, 2.0, 3.0));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) DoorMesh->SetStaticMesh(Cube.Object);
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (Material.Succeeded()) DoorMesh->SetMaterial(0, Material.Object);
}

void ADefectDoor::BeginPlay()
{
    Super::BeginPlay();
    ClosedLocation = GetActorLocation();
    if (UMaterialInstanceDynamic* Material = DoorMesh->CreateDynamicMaterialInstance(0))
    {
        Material->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.04f, 0.18f, 0.25f));
    }

    if (IsValid(Terminal))
    {
        Terminal->OnCaptured.AddUObject(this, &ADefectDoor::Open);
        if (Terminal->IsCaptured()) Open();
    }
}

void ADefectDoor::Open()
{
    if (bOpening || bOpen) return;
    bOpening = true;
    UDefectGameInstance::PlayCue(this, EDefectSound::Door, true, GetActorLocation());
    SetActorTickEnabled(true);
    UE_LOG(LogDEFECT, Display, TEXT("Door opening: %s"), *GetName());
    OnUnlocked.Broadcast();
}

void ADefectDoor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!bOpening) return;

    Progress = FMath::Clamp(Progress + FMath::Max(DeltaSeconds, 0.0f), 0.0f, 1.0f);
    SetActorLocation(ClosedLocation + FVector(0.0, 0.0, 310.0 * Progress));
    if (Progress >= 1.0f)
    {
        bOpening = false;
        bOpen = true;
        SetActorTickEnabled(false);
        UE_LOG(LogDEFECT, Display, TEXT("Door opened: %s"), *GetName());
    }
}
