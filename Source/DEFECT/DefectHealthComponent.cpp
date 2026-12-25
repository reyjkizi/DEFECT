#include "DefectHealthComponent.h"
#include "DefectGameInstance.h"
#include "Engine/World.h"

bool UDefectHealthComponent::ApplyDamage(float Amount)
{
    if (!FMath::IsFinite(Amount) || Amount <= 0.0f || IsDepleted()) return false;

    CurrentHealth = FMath::Max(0.0f, CurrentHealth - Amount);
    UDefectGameInstance::PlayCue(this, EDefectSound::Damage);
    if (GetWorld()) LastDamageTime = GetWorld()->GetTimeSeconds();
    if (IsDepleted()) OnDepleted.Broadcast();
    return true;
}

void UDefectHealthComponent::RestoreTravelHealth(float Amount)
{
    if (FMath::IsFinite(Amount) && Amount > 0.0f)
        CurrentHealth = FMath::Min(Amount, MaxHealth);
}

bool UDefectHealthComponent::WasRecentlyDamaged() const
{
    return GetWorld() && GetWorld()->GetTimeSeconds() - LastDamageTime < 0.25f;
}
