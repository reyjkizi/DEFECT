#include "DefectGameInstance.h"
#include "DEFECTCharacter.h"
#include "DefectEnergyComponent.h"
#include "DefectHealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Font.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"
#include "UObject/ConstructorHelpers.h"
#include "Misc/ConfigCacheIni.h"
#include "DEFECT.h"

UDefectGameInstance::UDefectGameInstance()
{
    SoundCues.SetNum(int32(EDefectSound::Count));
    static ConstructorHelpers::FObjectFinder<USoundWave> Pulse(TEXT("/Game/Defect/Audio/SFX_Pulse.SFX_Pulse"));
    SoundCues[int32(EDefectSound::Pulse)] = Pulse.Object;
    static ConstructorHelpers::FObjectFinder<USoundWave> Impact(TEXT("/Game/Defect/Audio/SFX_Impact.SFX_Impact"));
    SoundCues[int32(EDefectSound::Impact)] = Impact.Object;
    static ConstructorHelpers::FObjectFinder<USoundWave> Capture(TEXT("/Game/Defect/Audio/SFX_Capture.SFX_Capture"));
    SoundCues[int32(EDefectSound::Capture)] = Capture.Object;
    static ConstructorHelpers::FObjectFinder<USoundWave> Denied(TEXT("/Game/Defect/Audio/SFX_Denied.SFX_Denied"));
    SoundCues[int32(EDefectSound::Denied)] = Denied.Object;
    static ConstructorHelpers::FObjectFinder<USoundWave> Door(TEXT("/Game/Defect/Audio/SFX_Door.SFX_Door"));
    SoundCues[int32(EDefectSound::Door)] = Door.Object;
    static ConstructorHelpers::FObjectFinder<USoundWave> FieldOff(TEXT("/Game/Defect/Audio/SFX_FieldOff.SFX_FieldOff"));
    SoundCues[int32(EDefectSound::FieldOff)] = FieldOff.Object;
    static ConstructorHelpers::FObjectFinder<USoundWave> FieldOn(TEXT("/Game/Defect/Audio/SFX_FieldOn.SFX_FieldOn"));
    SoundCues[int32(EDefectSound::FieldOn)] = FieldOn.Object;
    static ConstructorHelpers::FObjectFinder<USoundWave> WaveEnergy(TEXT("/Game/Defect/Audio/SFX_Energy.SFX_Energy"));
    SoundCues[int32(EDefectSound::Energy)] = WaveEnergy.Object;
    static ConstructorHelpers::FObjectFinder<USoundWave> Relay(TEXT("/Game/Defect/Audio/SFX_Relay.SFX_Relay"));
    SoundCues[int32(EDefectSound::Relay)] = Relay.Object;
    static ConstructorHelpers::FObjectFinder<USoundWave> Damage(TEXT("/Game/Defect/Audio/SFX_Damage.SFX_Damage"));
    SoundCues[int32(EDefectSound::Damage)] = Damage.Object;
    static ConstructorHelpers::FObjectFinder<USoundWave> Complete(TEXT("/Game/Defect/Audio/SFX_Complete.SFX_Complete"));
    SoundCues[int32(EDefectSound::Complete)] = Complete.Object;
    static ConstructorHelpers::FObjectFinder<USoundWave> Destroy(TEXT("/Game/Defect/Audio/SFX_Destroy.SFX_Destroy"));
    SoundCues[int32(EDefectSound::Destroy)] = Destroy.Object;
    static ConstructorHelpers::FObjectFinder<UFont> Font(TEXT("/Game/Defect/UI/F_DefectSigns.F_DefectSigns"));
    SignFont = Font.Object;
}

void UDefectGameInstance::Init()
{
    Super::Init();
    if (GConfig)
    {
        GConfig->GetBool(TEXT("DEFECT.Settings"), TEXT("Russian"), bRussianLanguage, GGameUserSettingsIni);
        GConfig->GetBool(TEXT("DEFECT.Settings"), TEXT("Muted"), bSoundMuted, GGameUserSettingsIni);
    }
    SpatialAttenuation = NewObject<USoundAttenuation>(this);
    SpatialAttenuation->Attenuation.bAttenuate = true;
    SpatialAttenuation->Attenuation.bSpatialize = true;
    SpatialAttenuation->Attenuation.AttenuationShapeExtents = FVector(160, 0, 0);
    SpatialAttenuation->Attenuation.FalloffDistance = 1150;
}

void UDefectGameInstance::SetRussianLanguage(bool bRussian)
{
    bRussianLanguage = bRussian;
    if (GConfig)
    {
        GConfig->SetBool(TEXT("DEFECT.Settings"), TEXT("Russian"), bRussianLanguage, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
}

void UDefectGameInstance::SetSoundMuted(bool bMuted)
{
    bSoundMuted = bMuted;
    if (GConfig)
    {
        GConfig->SetBool(TEXT("DEFECT.Settings"), TEXT("Muted"), bSoundMuted, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
}

int32 UDefectGameInstance::GetLoadedSoundCount() const
{
    int32 Count = 0;
    for (const USoundBase* Cue : SoundCues) if (IsValid(Cue)) ++Count;
    return Count;
}

void UDefectGameInstance::PlayCue(const UObject* Context, EDefectSound Cue, bool bSpatial, FVector Location)
{
    if (!Context || !Context->GetWorld()) return;
    const UDefectGameInstance* Session = Cast<UDefectGameInstance>(UGameplayStatics::GetGameInstance(Context));
    const int32 Index = int32(Cue);
    if (!Session || Session->bSoundMuted || !Session->SoundCues.IsValidIndex(Index) || !IsValid(Session->SoundCues[Index])) return;
    USoundBase* Sound = Session->SoundCues[Index];
    const float Volume = Cue == EDefectSound::Denied ? 0.28f : bSpatial ? 0.55f : 0.42f;
    if (bSpatial)
        UGameplayStatics::PlaySoundAtLocation(Context, Sound, Location, FRotator::ZeroRotator, Volume, 1.0f, 0.0f, Session->SpatialAttenuation);
    else
        UGameplayStatics::PlaySound2D(Context, Sound, Volume);
    UE_LOG(LogDEFECT, Verbose, TEXT("Audio cue %d"), Index);
}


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
