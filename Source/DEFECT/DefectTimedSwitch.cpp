#include "DefectTimedSwitch.h"
#include "DefectGameInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "DEFECT.h"

namespace
{
    void SetColor(AActor* Actor, const FLinearColor& Color)
    {
        if (!IsValid(Actor)) return;
        if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Actor->GetRootComponent()))
        {
            if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0))
                Material->SetVectorParameterValue(TEXT("Color"), Color);
        }
    }
}

ADefectTimedSwitch::ADefectTimedSwitch()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
}

void ADefectTimedSwitch::BeginPlay()
{
    Super::BeginPlay();
    SetIndicatorColor(FLinearColor(1.0f, 0.43f, 0.03f));
    SetColor(Barrier, FLinearColor(0.025f, 0.22f, 0.9f));
}

bool ADefectTimedSwitch::CanBeCaptured() const
{
    return IsValid(Barrier) && Barrier != this && !bInterferenceActive && Super::CanBeCaptured();
}

bool ADefectTimedSwitch::TryCapture()
{
    if (!CanBeCaptured()) return false;
    bInterferenceActive = true;
    UDefectGameInstance::PlayCue(this, EDefectSound::FieldOff, true, GetActorLocation());
    RemainingTime = 6.0f;
    Barrier->SetActorEnableCollision(false);
    Barrier->SetActorHiddenInGame(true);
    SetIndicatorColor(FLinearColor(0.03f, 0.65f, 0.15f));
    SetActorTickEnabled(true);
    UE_LOG(LogDEFECT, Display, TEXT("Temporary interference started: %s"), *GetName());
    return true;
}

void ADefectTimedSwitch::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!bInterferenceActive) return;
    RemainingTime = FMath::Max(0.0f, RemainingTime - FMath::Max(0.0f, DeltaSeconds));
    if (RemainingTime > 0.0f) return;

    if (IsValid(Barrier))
    {
        // Wait until the playing space is empty; never restore a solid field through a pawn or scout.
        FVector Origin, Extent;
        Barrier->GetActorBounds(false, Origin, Extent);
        FCollisionObjectQueryParams Objects;
        Objects.AddObjectTypesToQuery(ECC_Pawn);
        Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
        FCollisionQueryParams Params(SCENE_QUERY_STAT(DefectBarrierClear), false, this);
        Params.AddIgnoredActor(Barrier);
        if (GetWorld()->OverlapAnyTestByObjectType(Origin, FQuat::Identity, Objects,
            FCollisionShape::MakeBox(Extent), Params)) return;
        Barrier->SetActorEnableCollision(true);
        Barrier->SetActorHiddenInGame(false);
    }
    bInterferenceActive = false;
    UDefectGameInstance::PlayCue(this, EDefectSound::FieldOn, true, GetActorLocation());
    SetIndicatorColor(FLinearColor(1.0f, 0.43f, 0.03f));
    SetActorTickEnabled(false);
    UE_LOG(LogDEFECT, Display, TEXT("Temporary interference ended: %s"), *GetName());
}
