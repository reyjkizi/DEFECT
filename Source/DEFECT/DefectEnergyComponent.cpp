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

bool UDefectEnergyComponent::OwnsAlly(const ADefectRobot* Robot) const
{
    return Robot && CapturedAllies.ContainsByPredicate([Robot](const TWeakObjectPtr<ADefectRobot>& Entry)
    {
        return IsActiveAlly(Entry) && Entry.Get() == Robot;
    });
}

ADefectRobot* UDefectEnergyComponent::FindNearestAlly(const FVector& Location) const
{
    ADefectRobot* Nearest = nullptr;
    double BestDistance = TNumericLimits<double>::Max();
    for (const TWeakObjectPtr<ADefectRobot>& Entry : CapturedAllies)
    {
        if (!IsActiveAlly(Entry)) continue;
        const double Distance = FVector::DistSquared2D(Location, Entry->GetActorLocation());
        if (Distance < BestDistance)
        {
            BestDistance = Distance;
            Nearest = Entry.Get();
        }
    }
    return Nearest;
}

void UDefectEnergyComponent::RecallAllies()
{
    for (const TWeakObjectPtr<ADefectRobot>& Entry : CapturedAllies)
    {
        if (IsActiveAlly(Entry)) Entry->SetHoldingPosition(false);
    }
}

bool UDefectEnergyComponent::ReleaseAlly(ADefectRobot* Robot)
{
    if (!OwnsAlly(Robot) || !Robot->Destroy()) return false;
    CapturedAllies.RemoveAll([](const TWeakObjectPtr<ADefectRobot>& Entry)
    {
        return !IsActiveAlly(Entry);
    });
    return true;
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

    ConsumeOperationCost();
    return true;
}

bool UDefectEnergyComponent::TrySpendOperation()
{
    if (!CanCapture()) return false;
    ConsumeOperationCost();
    return true;
}

void UDefectEnergyComponent::ConsumeOperationCost()
{
    CurrentEnergy -= CaptureCost;
    CooldownRemaining = CooldownDuration;
    RegenDelayRemaining = RegenDelay;
}

float UDefectEnergyComponent::RestoreEnergy(float Amount)
{
    if (!FMath::IsFinite(Amount) || Amount <= 0.0f) return 0.0f;
    const float Before = CurrentEnergy;
    CurrentEnergy = FMath::Min(CurrentEnergy + Amount, MaxEnergy);
    return CurrentEnergy - Before;
}

void UDefectEnergyComponent::RestoreTravelState(float Energy, float Cooldown, float RegenDelaySeconds)
{
    CurrentEnergy = FMath::Clamp(Energy, 0.0f, MaxEnergy);
    CooldownRemaining = FMath::Clamp(Cooldown, 0.0f, CooldownDuration);
    RegenDelayRemaining = FMath::Clamp(RegenDelaySeconds, 0.0f, RegenDelay);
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

