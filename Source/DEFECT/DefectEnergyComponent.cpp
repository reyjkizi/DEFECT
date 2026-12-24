#include "DefectEnergyComponent.h"
#include "DefectTarget.h"
#include "DefectRobot.h"

namespace
{
    bool IsActiveAlly(const TWeakObjectPtr<ADefectRobot>& Entry)
    {
        const ADefectRobot* Robot = Entry.Get();
        return Robot && !Robot->IsActorBeingDestroyed() && Robot->IsCaptured();
    }
}

UDefectEnergyComponent::UDefectEnergyComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

bool UDefectEnergyComponent::CanCapture() const
{
    return CurrentEnergy >= CaptureCost && CooldownRemaining <= 0.0f;
}

int32 UDefectEnergyComponent::GetAllyCount() const
{
    int32 Count = 0;
    for (const TWeakObjectPtr<ADefectRobot>& Entry : CapturedAllies)
    {
        if (IsActiveAlly(Entry)) ++Count;
    }
    return Count;
}

bool UDefectEnergyComponent::TryCapture(ADefectTarget* Target)
{
    if (!CanCapture() || !IsValid(Target)) return false;

    ADefectRobot* Robot = Cast<ADefectRobot>(Target);
    if (Robot && GetAllyCount() >= MaxAllies) return false;
    if (!Target->TryCapture()) return false;

    if (Robot)
    {
        CapturedAllies.RemoveAll([](const TWeakObjectPtr<ADefectRobot>& Entry)
        {
            return !IsActiveAlly(Entry);
        });
        const bool bLeftOccupied = CapturedAllies.ContainsByPredicate([](const TWeakObjectPtr<ADefectRobot>& Entry)
        {
            return Entry.IsValid() && Entry->GetFollowSlot() == 0;
        });
        Robot->SetFollowSlot(bLeftOccupied ? 1 : 0);
        CapturedAllies.Add(Robot);
    }

    CurrentEnergy -= CaptureCost;
    CooldownRemaining = CooldownDuration;
    RegenDelayRemaining = RegenDelay;
    return true;
}

void UDefectEnergyComponent::AdvanceTime(float DeltaSeconds)
{
    DeltaSeconds = FMath::Max(DeltaSeconds, 0.0f);
    const float RegenTime = FMath::Max(DeltaSeconds - RegenDelayRemaining, 0.0f);
    CooldownRemaining = FMath::Max(CooldownRemaining - DeltaSeconds, 0.0f);
    RegenDelayRemaining = FMath::Max(RegenDelayRemaining - DeltaSeconds, 0.0f);
    CurrentEnergy = FMath::Min(CurrentEnergy + RegenTime * RegenRate, MaxEnergy);
}

void UDefectEnergyComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    AdvanceTime(DeltaTime);
}

