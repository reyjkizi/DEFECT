#include "DefectLabObjective.h"
#include "DefectGameInstance.h"
#include "DefectText.h"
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
    if (UDefectGameInstance::GetSectorNumber(this) >= 2)
        if (const UDefectGameInstance* Session = GetGameInstance<UDefectGameInstance>())
            PriorSectorSeconds = Session->GetPreviousSeconds();
    // Placed robots count as resolved when captured or destroyed.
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

int32 ADefectLabObjective::CountHostileRobots() const
{
    int32 Count = 0;
    for (TActorIterator<ADefectRobot> It(GetWorld()); It; ++It)
        if (IsValid(*It) && !It->IsActorBeingDestroyed() && It->IsHostile()) ++Count;
    return Count;
}

int32 ADefectLabObjective::GetCompletedCount() const
{
    if (bComplete)
    {
        return 4;
    }

    if (IsValid(CoreTerminal))
    {
        if (!CoreTerminal->IsCaptured()) return 0;
        return CountHostileRobots() == 0 ? 3 : bRobotResolved ? 2 : 1;
    }
    if (IsValid(PowerGrid)) return int32(bRobotResolved) + PowerGrid->GetPoweredCount();
    return int32(bRobotResolved) + int32(IsValid(FirstGate) && FirstGate->IsUnlocked())
        + int32(IsValid(ServicePanel) && ServicePanel->IsCaptured());
}

FString ADefectLabObjective::GetObjectiveText(bool bRussian) const
{
    const auto T = [bRussian](const TCHAR* Text) { return DefectText::Translate(Text, bRussian); };
    if (bComplete)
    {
        return T(TEXT("TRIAL COMPLETE"));
    }
    if (IsValid(CoreTerminal))
    {
        if (!CoreTerminal->IsCaptured()) return T(TEXT("Disable the core terminal (E)"));
        const int32 Remaining = CountHostileRobots();
        if (Remaining > 0) return FString::Printf(TEXT("%s %d %s"), T(TEXT("ALARM | Neutralize guards:")), Remaining, T(TEXT("remaining")));
        return T(TEXT("CORE OFFLINE | Reach evacuation"));
    }
    if (!bRobotResolved)
    {
        return T(TEXT("Neutralize a robot: LMB weaken / finish, E capture"));
    }
    if (IsValid(PowerGrid))
    {
        if (!PowerGrid->IsPowered())
            return FString::Printf(TEXT("%s   %d / 2"), T(TEXT("Restore power nodes")), PowerGrid->GetPoweredCount());
        return T(TEXT("Disrupt the field and reach the EXIT"));
    }
    if (!IsValid(FirstGate) || !FirstGate->IsUnlocked())
    {
        return T(*FirstGateHint);
    }
    if (!IsValid(ServicePanel) || !ServicePanel->IsCaptured())
    {
        return T(TEXT("Control the scout and activate the service panel"));
    }
    if (IsValid(FinalGate) && !FinalGate->IsUnlocked())
        return T(TEXT("Cross the field and activate the transfer relay (E / F)"));
    return T(TEXT("Disrupt the field and reach the EXIT"));
}

void ADefectLabObjective::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (IsValid(CoreTerminal) && CoreTerminal->IsCaptured() && CountHostileRobots() == 0 && IsValid(FinalGate))
        FinalGate->Open();
    const ADEFECTCharacter* Character = GetPlayerCharacter();
    if (!bComplete && Character && !Character->IsDefeated() && !Character->GetControlledScout()
        && GetCompletedCount() == 3
        && (!IsValid(FinalGate) || FinalGate->IsUnlocked())
        && ExitZone->Bounds.GetBox().IsInsideOrOn(Character->GetActorLocation()))
    {
        CompletionSeconds = GetElapsedSeconds();
        bComplete = true;
        UDefectGameInstance::PlayCue(this, EDefectSound::Complete);
        SetActorTickEnabled(false);
        UGameplayStatics::SetGamePaused(this, true);
        if (ADEFECTPlayerController* PC = Cast<ADEFECTPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
                PC->ContinueTrial();
    }
}
