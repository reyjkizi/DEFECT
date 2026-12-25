#include "DefectAllyRelay.h"
#include "DefectGameInstance.h"
#include "DefectDoor.h"
#include "DefectRobot.h"
#include "DefectEnergyComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ADefectAllyRelay::ADefectAllyRelay()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    PrimaryActorTick.TickInterval = 0.1f;

    RelayMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RelayMesh"));
    SetRootComponent(RelayMesh);
    RelayMesh->SetRelativeScale3D(FVector(1.6, 1.6, 0.12));
    RelayMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    RelayMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    RelayMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    RelayMesh->SetCanEverAffectNavigation(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) RelayMesh->SetStaticMesh(Cube.Object);
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (Material.Succeeded()) RelayMesh->SetMaterial(0, Material.Object);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Model(TEXT("/Game/Defect/Art/Devices/SM_Relay.SM_Relay"));
    RelayModel = Model.Object;
}

void ADefectAllyRelay::BeginPlay()
{
    Super::BeginPlay();
    if (RelayModel)
    {
        RelayAppearance = NewObject<UStaticMeshComponent>(this, TEXT("RelayAppearance"));
        RelayAppearance->SetupAttachment(RelayMesh);
        RelayAppearance->SetStaticMesh(RelayModel);
        RelayAppearance->SetRelativeScale3D(FVector(1.f / 1.6f, 1.f / 1.6f, 1.f / .12f));
        RelayAppearance->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        RelayAppearance->SetGenerateOverlapEvents(false);
        RelayAppearance->SetCanEverAffectNavigation(false);
        AddInstanceComponent(RelayAppearance);
        RelayAppearance->RegisterComponent();
        RelayMesh->SetVisibility(false, false);
        RelayMesh->SetHiddenInGame(true, false);
    }
    if (IsValid(Door)) Door->OnUnlocked.AddUObject(this, &ADefectAllyRelay::HandleDoorUnlocked);
    UpdateVisuals();
}

bool ADefectAllyRelay::HasAssignment() const
{
    const ADefectRobot* Robot = AssignedRobot.Get();
    return IsValid(Robot) && !Robot->IsActorBeingDestroyed() && Robot->IsCaptured() && Robot->GetAssignedRelay() == this;
}

bool ADefectAllyRelay::AssignRobot(ADefectRobot* Robot)
{
    if (bActivated || HasAssignment() || !IsValid(Door) || Door->IsUnlocked() || !IsValid(Robot) ||
        Robot->GetWorld() != GetWorld() || !Robot->AssignRelay(this)) return false;

    AssignedRobot = Robot;
    SetActorTickEnabled(true);
    UpdateVisuals();
    return true;
}

void ADefectAllyRelay::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    ADefectRobot* Robot = AssignedRobot.Get();
    if (!HasAssignment() || !IsValid(Door))
    {
        if (Robot && Robot->GetAssignedRelay() == this) Robot->SetHoldingPosition(false);
        AssignedRobot.Reset();
        SetActorTickEnabled(false);
        UpdateVisuals();
        return;
    }

    const FVector Relative = Robot->GetActorLocation() - GetActorLocation();
    if (Relative.SizeSquared2D() > FMath::Square(50.0) || FMath::Abs(Relative.Z) > 160.0) return;

    Robot->SetHoldingPosition(true);
    ActivateRelay();
}

bool ADefectAllyRelay::IsLinkedDoorUnlocked() const
{
    return IsValid(Door) && Door->IsUnlocked();
}

bool ADefectAllyRelay::TryEmergencyOverride(UDefectEnergyComponent* Energy)
{
    return IsValid(Energy) && Energy->GetAllyCount() == 0 && !HasAssignment() && TryManualOverride(Energy);
}

bool ADefectAllyRelay::TryManualOverride(UDefectEnergyComponent* Energy)
{
    if (bActivated || !IsValid(Door) || Door->IsUnlocked() || !IsValid(Energy)) return false;
    if (!Energy->TrySpendOperation()) return false;
    ActivateRelay();
    return true;
}

void ADefectAllyRelay::ActivateRelay()
{
    bActivated = true;
    UDefectGameInstance::PlayCue(this, EDefectSound::Relay, true, GetActorLocation());
    Door->Open();
    HandleDoorUnlocked();
}

void ADefectAllyRelay::HandleDoorUnlocked()
{
    // An external terminal or manual override makes an assigned robot unnecessary.
    if (ADefectRobot* Robot = AssignedRobot.Get(); IsValid(Robot) && Robot->GetAssignedRelay() == this)
        Robot->SetHoldingPosition(false);
    AssignedRobot.Reset();
    SetActorTickEnabled(false);
    UpdateVisuals();
}

void ADefectAllyRelay::UpdateVisuals()
{
    UStaticMeshComponent* Visual = RelayAppearance ? RelayAppearance.Get() : RelayMesh.Get();
    const int32 Slot = RelayAppearance ? Visual->GetMaterialIndex(TEXT("M_DefectIndicator")) : 0;
    if (Slot == INDEX_NONE) return;
    UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Visual->GetMaterial(Slot));
    if (!Material) Material = Visual->CreateDynamicMaterialInstance(Slot);
    if (Material)
    {
        const FLinearColor Color = bActivated || IsLinkedDoorUnlocked() ? FLinearColor(0.04f, 0.8f, 0.15f)
            : (HasAssignment() ? FLinearColor(1.0f, 0.55f, 0.03f) : FLinearColor(0.03f, 0.65f, 0.85f));
        Material->SetVectorParameterValue(TEXT("Color"), Color);
    }
}
