#include "DefectScout.h"
#include "Engine/World.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ADefectScout::ADefectScout()
{
    UStaticMeshComponent* Mesh = CastChecked<UStaticMeshComponent>(GetRootComponent());
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetRelativeScale3D(FVector(0.9, 0.8, 0.8));
    Mesh->SetCanEverAffectNavigation(false);
    UStaticMeshComponent* Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RobotAppearance"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Model(TEXT("/Game/Defect/Art/Robots/SM_Scout.SM_Scout"));
    ConfigureAppearance(Visual, Model.Object, FVector(1.0f / 0.9f, 1.25f, 1.25f));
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

ADefectTarget* ADefectScout::GetAimedPanel() const
{
    if (!IsCaptured() || !GetWorld()) return nullptr;
    const FVector Start = ScoutCamera->GetComponentLocation();
    const FVector End = Start + ScoutCamera->GetForwardVector() * 220.0;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DefectScoutPanel), false, this);
    FHitResult Hit;
    if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params)) return nullptr;
    ADefectTarget* Target = Cast<ADefectTarget>(Hit.GetActor());
    return Target && Target->IsScoutOnly() ? Target : nullptr;
}
bool ADefectScout::TryActivatePanel()
{
    ADefectTarget* Panel = GetAimedPanel();
    return Panel && Panel->CompleteCapture();
}
