#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "DefectGameInstance.generated.h"

class ADEFECTCharacter;
class USoundBase;
class USoundAttenuation;
class UFont;

enum class EDefectSound : uint8
{
    Pulse, Impact, Capture, Denied, Door, FieldOff, FieldOn, Energy, Relay, Damage, Complete, Destroy, Count
};

// GameInstance outlives a map; only value data is carried, never actors.
UCLASS()
class DEFECT_API UDefectGameInstance : public UGameInstance
{
    GENERATED_BODY()

public:
    UDefectGameInstance();
    virtual void Init() override;
    bool IsRussianLanguage() const { return bRussianLanguage; }
    void SetRussianLanguage(bool bRussian);
    bool IsSoundMuted() const { return bSoundMuted; }
    void SetSoundMuted(bool bMuted);
    UFont* GetSignFont() const { return SignFont; }
    static void PlayCue(const UObject* Context, EDefectSound Cue, bool bSpatial = false, FVector Location = FVector::ZeroVector);
    UFUNCTION(BlueprintPure, Category="Audio")
    int32 GetLoadedSoundCount() const;

    static constexpr const TCHAR* FirstMap = TEXT("/Game/Defect/Maps/Lvl_Sector01");
    static constexpr const TCHAR* SecondMap = TEXT("/Game/Defect/Maps/Lvl_Sector02_Power");
    static constexpr const TCHAR* ThirdMap = TEXT("/Game/Defect/Maps/Lvl_Sector03_Core");
    static int32 GetSectorNumber(const UObject* Context);

    bool SavePlayer(const ADEFECTCharacter* Player, float ElapsedSeconds);
    bool RestorePlayer(ADEFECTCharacter* Player);
    void ResetCampaign();
    bool HasPreviousSector() const { return PreviousSectorCount > 0; }
    int32 GetPreviousSectorCount() const { return PreviousSectorCount; }
    float GetPreviousSeconds() const { return PreviousSeconds; }

private:
    bool bRussianLanguage = true;
    bool bSoundMuted = false;
    UPROPERTY()
    TArray<TObjectPtr<USoundBase>> SoundCues;
    UPROPERTY()
    TObjectPtr<USoundAttenuation> SpatialAttenuation;
    UPROPERTY()
    TObjectPtr<UFont> SignFont;

    int32 PreviousSectorCount = 0;
    bool bPendingRestore = false;
    float PreviousSeconds = 0.0f;
    float Health = 100.0f;
    float Energy = 100.0f;
    float Cooldown = 0.0f;
    float RegenDelay = 0.0f;
};
