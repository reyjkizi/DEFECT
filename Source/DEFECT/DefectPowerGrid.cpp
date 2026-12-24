#include "DefectPowerGrid.h"
#include "DefectDoor.h"
#include "DefectTarget.h"
#include "Components/SceneComponent.h"

ADefectPowerGrid::ADefectPowerGrid()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("PowerGrid")));
}

bool ADefectPowerGrid::HasValidLinks() const
{
    return IsValid(NodeA) && IsValid(NodeB) && NodeA != NodeB && IsValid(Door);
}

int32 ADefectPowerGrid::GetPoweredCount() const
{
    return HasValidLinks() ? int32(NodeA->IsCaptured()) + int32(NodeB->IsCaptured()) : 0;
}

void ADefectPowerGrid::BeginPlay()
{
    Super::BeginPlay();
    if (!HasValidLinks()) return;
    NodeA->OnCaptured.AddUObject(this, &ADefectPowerGrid::UpdatePower);
    NodeB->OnCaptured.AddUObject(this, &ADefectPowerGrid::UpdatePower);
    UpdatePower();
}

void ADefectPowerGrid::UpdatePower()
{
    if (IsPowered()) Door->Open();
}
