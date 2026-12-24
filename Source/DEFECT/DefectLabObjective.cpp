#include "DefectLabObjective.h"
#include "DEFECTCharacter.h"
#include "DefectEnergyComponent.h"
#include "DefectTarget.h"
#include "DefectDoor.h"
#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

ADefectLabObjective::ADefectLabObjective()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.1f;

    ExitZone = CreateDefaultSubobject<UBoxComponent>(TEXT("ExitZone"));
    SetRootComponent(ExitZone);
    ExitZone->SetBoxExtent(FVector(35, 145, 105));
    ExitZone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    ExitZone->SetCollisionResponseToAllChannels(ECR_Ignore);
    ExitZone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    ExitZone->SetGenerateOverlapEvents(true);
    ExitZone->SetCanEverAffectNavigation(false);
}

void ADefectLabObjective::BeginPlay()
{
    Super::BeginPlay();
    TrialStartSeconds = GetWorld()->GetTimeSeconds();
}

float ADefectLabObjective::GetElapsedSeconds() const
{
    return bComplete ? CompletionSeconds : FMath::Max(0.0f, GetWorld()->GetTimeSeconds() - TrialStartSeconds);
}

ADEFECTCharacter* ADefectLabObjective::GetPlayerCharacter() const
{
    return Cast<ADEFECTCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
}

bool ADefectLabObjective::HasAlly() const
{
    const ADEFECTCharacter* Character = GetPlayerCharacter();
    const UDefectEnergyComponent* Energy = Character ? Character->GetImplantEnergy() : nullptr;
    return Energy && Energy->GetAllyCount() > 0;
}

int32 ADefectLabObjective::GetCompletedCount() const
{
    if (bComplete)
    {
        return 4;
    }

    return int32(HasAlly()) + int32(IsValid(FirstGate) && FirstGate->IsUnlocked())
        + int32(IsValid(ServicePanel) && ServicePanel->IsCaptured());
}

FString ADefectLabObjective::GetObjectiveText() const
{
    if (bComplete)
    {
        return TEXT("TRIAL COMPLETE");
    }
    if (!HasAlly())
    {
        return TEXT("Recruit a robot: LMB weaken, E capture");
    }
    if (!IsValid(FirstGate) || !FirstGate->IsUnlocked())
    {
        return TEXT("Open gate: terminal E or ally relay F");
    }
    if (!IsValid(ServicePanel) || !ServicePanel->IsCaptured())
    {
        return TEXT("Control the scout and activate the service panel");
    }
    return TEXT("Disrupt the field and reach the EXIT");
}

void ADefectLabObjective::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const ADEFECTCharacter* Character = GetPlayerCharacter();
    if (!bComplete && Character && !Character->IsDefeated() && !Character->GetControlledScout()
        && GetCompletedCount() == 3
        && ExitZone->Bounds.GetBox().IsInsideOrOn(Character->GetActorLocation()))
    {
        CompletionSeconds = GetElapsedSeconds();
        bComplete = true;
        SetActorTickEnabled(false);
        UGameplayStatics::SetGamePaused(this, true);
    }
}
