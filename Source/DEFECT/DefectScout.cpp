#include "DefectScout.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

ADefectScout::ADefectScout()
{
    UStaticMeshComponent* Mesh = CastChecked<UStaticMeshComponent>(GetRootComponent());
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetRelativeScale3D(FVector(0.9, 0.8, 0.8));
    Mesh->SetCanEverAffectNavigation(false);
    ScoutCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ScoutCamera"));
    ScoutCamera->SetupAttachment(Mesh);
    ScoutCamera->SetRelativeLocation(FVector(65, 0, 65));
    ScoutCamera->bUsePawnControlRotation = false;
}

void ADefectScout::MoveScout(float Right, float Forward, float DeltaSeconds)
{
    if (!IsCaptured()) return;
    const FVector Direction = (GetActorForwardVector() * Forward + GetActorRightVector() * Right).GetClampedToMaxSize(1.0);
    AddActorWorldOffset(Direction * 240.0f * FMath::Max(0.0f, DeltaSeconds), true);
}

void ADefectScout::LookScout(float Yaw, float Pitch)
{
    if (!IsCaptured()) return;
    AddActorWorldRotation(FRotator(0, Yaw, 0));
    const float NewPitch = FMath::Clamp(ScoutCamera->GetRelativeRotation().Pitch + Pitch, -65.0, 65.0);
    ScoutCamera->SetRelativeRotation(FRotator(NewPitch, 0, 0));
}
