#include "DefectGameInstance.h"
#include "DEFECTCharacter.h"
#include "DefectEnergyComponent.h"
#include "DefectHealthComponent.h"
#include "Kismet/GameplayStatics.h"

int32 UDefectGameInstance::GetSectorNumber(const UObject* Context)
{
    const FString Name = UGameplayStatics::GetCurrentLevelName(Context, true);
    if (Name == TEXT("Lvl_Sector01")) return 1;
    if (Name == TEXT("Lvl_Sector02_Power")) return 2;
    if (Name == TEXT("Lvl_Sector03_Core")) return 3;
    return 0;
}

bool UDefectGameInstance::SavePlayer(const ADEFECTCharacter* Player, float ElapsedSeconds)
{
    if (!IsValid(Player) || Player->IsDefeated() || bPendingRestore || PreviousSectorCount >= 2 ||
        !FMath::IsFinite(ElapsedSeconds) || ElapsedSeconds < PreviousSeconds) return false;

    Health = Player->GetHealth()->GetHealth();
    const UDefectEnergyComponent* Implant = Player->GetImplantEnergy();
    Energy = Implant->GetEnergy();
    Cooldown = Implant->GetCooldownRemaining();
    RegenDelay = Implant->GetRegenDelayRemaining();
    PreviousSeconds = ElapsedSeconds;
    ++PreviousSectorCount;
    bPendingRestore = true;
    return true;
}

bool UDefectGameInstance::RestorePlayer(ADEFECTCharacter* Player)
{
    if (!bPendingRestore || !IsValid(Player)) return false;
    Player->GetHealth()->RestoreTravelHealth(Health);
    Player->GetImplantEnergy()->RestoreTravelState(Energy, Cooldown, RegenDelay);
    bPendingRestore = false;
    return true;
}

void UDefectGameInstance::ResetCampaign()
{
    PreviousSectorCount = 0;
    bPendingRestore = false;
    PreviousSeconds = 0.0f;
    Health = Energy = 100.0f;
    Cooldown = RegenDelay = 0.0f;
}