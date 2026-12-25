#include "DefectLabObjective.h"
#include "DefectGameInstance.h"
#include "DEFECTCharacter.h"
#include "DEFECTPlayerController.h"
#include "DefectRobot.h"
#include "EngineUtils.h"
#include "DefectTarget.h"
#include "DefectDoor.h"
#include "DefectPowerGrid.h"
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
    if (UDefectGameInstance::GetSectorNumber(this) == 2)
        if (const UDefectGameInstance* Session = GetGameInstance<UDefectGameInstance>())
            PriorSectorSeconds = Session->GetPreviousSeconds();
    // Sector and training lab use placed robots; dynamic waves will register their spawns here later.
    for (TActorIterator<ADefectRobot> It(GetWorld()); It; ++It)
    {
        ADefectRobot* Robot = *It;
        if (Robot->IsCaptured()) MarkRobotResolved();
        Robot->OnCaptured.AddUObject(this, &ADefectLabObjective::MarkRobotResolved);
        Robot->OnDestroyed.AddDynamic(this, &ADefectLabObjective::MarkRobotDestroyed);
    }
}

float ADefectLabObjective::GetElapsedSeconds() const
{
    return bComplete ? CompletionSeconds : PriorSectorSeconds + FMath::Max(0.0f, GetWorld()->GetTimeSeconds() - TrialStartSeconds);
}

ADEFECTCharacter* ADefectLabObjective::GetPlayerCharacter() const
{
    return Cast<ADEFECTCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
}

void ADefectLabObjective::MarkRobotResolved()
{
    bRobotResolved = true;
}

void ADefectLabObjective::MarkRobotDestroyed(AActor* DestroyedActor)
{
    MarkRobotResolved();
}

int32 ADefectLabObjective::GetCompletedCount() const
{
    if (bComplete)
    {
        return 4;
    }

    if (IsValid(PowerGrid)) return int32(bRobotResolved) + PowerGrid->GetPoweredCount();
    return int32(bRobotResolved) + int32(IsValid(FirstGate) && FirstGate->IsUnlocked())
        + int32(IsValid(ServicePanel) && ServicePanel->IsCaptured());
}

FString ADefectLabObjective::GetObjectiveText() const
{
    if (bComplete)
    {
        return TEXT("TRIAL COMPLETE");
    }
    if (!bRobotResolved)
    {
        return TEXT("Neutralize a robot: LMB weaken / finish, E capture");
    }
    if (IsValid(PowerGrid))
    {
        if (!PowerGrid->IsPowered())
            return FString::Printf(TEXT("Restore power nodes   %d / 2"), PowerGrid->GetPoweredCount());
        return TEXT("Disrupt the field and reach the EXIT");
    }
    if (!IsValid(FirstGate) || !FirstGate->IsUnlocked())
    {
        return FirstGateHint;
    }
    if (!IsValid(ServicePanel) || !ServicePanel->IsCaptured())
    {
        return TEXT("Control the scout and activate the service panel");
    }
    if (IsValid(FinalGate) && !FinalGate->IsUnlocked())
        return TEXT("Cross the field and activate the transfer relay (E / F)");
    return TEXT("Disrupt the field and reach the EXIT");
}

void ADefectLabObjective::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const ADEFECTCharacter* Character = GetPlayerCharacter();
    if (!bComplete && Character && !Character->IsDefeated() && !Character->GetControlledScout()
        && GetCompletedCount() == 3
        && (!IsValid(FinalGate) || FinalGate->IsUnlocked())
        && ExitZone->Bounds.GetBox().IsInsideOrOn(Character->GetActorLocation()))
    {
        CompletionSeconds = GetElapsedSeconds();
        bComplete = true;
        SetActorTickEnabled(false);
        UGameplayStatics::SetGamePaused(this, true);
        if (UDefectGameInstance::GetSectorNumber(this) == 1)
            if (ADEFECTPlayerController* PC = Cast<ADEFECTPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
                PC->ContinueTrial();
    }
}
