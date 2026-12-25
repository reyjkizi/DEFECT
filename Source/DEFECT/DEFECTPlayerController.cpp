// Copyright Epic Games, Inc. All Rights Reserved.


#include "DEFECTPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "DEFECTCameraManager.h"
#include "Blueprint/UserWidget.h"
#include "DEFECT.h"
#include "Widgets/Input/SVirtualJoystick.h"
#include "DefectLabObjective.h"
#include "DefectGameInstance.h"
#include "DEFECTCharacter.h"
#include "Components/InputComponent.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "HAL/PlatformTime.h"
#include "DefectText.h"
#include "Engine/TextRenderActor.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "EngineUtils.h"

ADEFECTPlayerController::ADEFECTPlayerController()
{
	// set the player camera manager class
	PlayerCameraManagerClass = ADEFECTCameraManager::StaticClass();
    PrimaryActorTick.bTickEvenWhenPaused = true;
}

void ADEFECTPlayerController::BeginPlay()
{
	Super::BeginPlay();
    if (IsLocalPlayerController()) RefreshWorldLanguage();

    // Fade in after a campaign transfer, not when a sector is opened independently.
    if (const UDefectGameInstance* Session = GetGameInstance<UDefectGameInstance>())
        if (UDefectGameInstance::GetSectorNumber(this) >= 2 && Session->HasPreviousSector())
            ArrivalFadeStart = FPlatformTime::Seconds();

	
	// only spawn touch controls on local player controllers
	if (ShouldUseTouchControls() && IsLocalPlayerController())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogDEFECT, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void ADEFECTPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ADEFECTPlayerController::ToggleTrialPause).bExecuteWhenPaused = true;
    InputComponent->BindKey(EKeys::P, IE_Pressed, this, &ADEFECTPlayerController::ToggleTrialPause).bExecuteWhenPaused = true;
    InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ADEFECTPlayerController::RestartTrial).bExecuteWhenPaused = true;
    InputComponent->BindKey(EKeys::X, IE_Pressed, this, &ADEFECTPlayerController::ExitTrial).bExecuteWhenPaused = true;
    InputComponent->BindKey(EKeys::L, IE_Pressed, this, &ADEFECTPlayerController::ToggleLanguage).bExecuteWhenPaused = true;
    InputComponent->BindKey(EKeys::M, IE_Pressed, this, &ADEFECTPlayerController::ToggleSound).bExecuteWhenPaused = true;

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Context
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}
		}
	}
	
}

bool ADEFECTPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}

bool ADEFECTPlayerController::CanLeaveTrial() const
{
    if (bTransitionPending) return false;
    const ADEFECTCharacter* TrialCharacter = Cast<ADEFECTCharacter>(GetPawn());
    if (TrialCharacter && TrialCharacter->IsDefeated()) return true;
    if (UGameplayStatics::IsGamePaused(this))
    {
        return true;
    }
    const ADefectLabObjective* Mission = Cast<ADefectLabObjective>(
        UGameplayStatics::GetActorOfClass(this, ADefectLabObjective::StaticClass()));
    return Mission && Mission->IsComplete();
}

void ADEFECTPlayerController::ToggleTrialPause()
{
    const ADEFECTCharacter* TrialCharacter = Cast<ADEFECTCharacter>(GetPawn());
    if (TrialCharacter && TrialCharacter->IsDefeated()) return;
    const ADefectLabObjective* Mission = Cast<ADefectLabObjective>(
        UGameplayStatics::GetActorOfClass(this, ADefectLabObjective::StaticClass()));
    if (Mission && Mission->IsComplete()) return;
    SetPause(!UGameplayStatics::IsGamePaused(this));
}

bool ADEFECTPlayerController::CanContinueTrial() const
{
    if (bTransitionPending) return false;
    const ADEFECTCharacter* TrialCharacter = Cast<ADEFECTCharacter>(GetPawn());
    const int32 Sector = UDefectGameInstance::GetSectorNumber(this);
    const UDefectGameInstance* Session = GetGameInstance<UDefectGameInstance>();
    if (!TrialCharacter || TrialCharacter->IsDefeated() || !Session ||
        !(Sector == 1 || (Sector == 2 && Session->HasPreviousSector()))) return false;
    const ADefectLabObjective* Mission = Cast<ADefectLabObjective>(
        UGameplayStatics::GetActorOfClass(this, ADefectLabObjective::StaticClass()));
    return Mission && Mission->IsComplete();
}

void ADEFECTPlayerController::ContinueTrial()
{
    if (!CanContinueTrial()) return;
    UDefectGameInstance* Session = GetGameInstance<UDefectGameInstance>();
    const ADefectLabObjective* Mission = Cast<ADefectLabObjective>(
        UGameplayStatics::GetActorOfClass(this, ADefectLabObjective::StaticClass()));
    if (!Session || !Mission || !Session->SavePlayer(Cast<ADEFECTCharacter>(GetPawn()), Mission->GetElapsedSeconds())) return;

    // The world stays paused so health, energy and gameplay time cannot drift during the fade.
    bTransitionPending = true;
    TransitionStart = FPlatformTime::Seconds();
    if (!UGameplayStatics::IsGamePaused(this)) SetPause(true);
}

float ADEFECTPlayerController::GetTransitionAlpha() const
{
    return bTransitionPending ? float(FMath::Clamp((FPlatformTime::Seconds() - TransitionStart) / TransitionDuration, 0.0, 1.0)) : 0.0f;
}

float ADEFECTPlayerController::GetArrivalFadeAlpha() const
{
    return ArrivalFadeStart >= 0.0 ? float(FMath::Clamp(1.0 - (FPlatformTime::Seconds() - ArrivalFadeStart) / ArrivalFadeDuration, 0.0, 1.0)) : 0.0f;
}

void ADEFECTPlayerController::TickActor(float DeltaTime, ELevelTick TickType, FActorTickFunction& ThisTickFunction)
{
    Super::TickActor(DeltaTime, TickType, ThisTickFunction);
    // TickActor runs even while paused; real time, unlike gameplay time, advances during the fade.
    if (bTransitionPending && !bTravelRequested && GetTransitionAlpha() >= 1.0f)
    {
        bTravelRequested = true;
        SetPause(false);
        UGameplayStatics::OpenLevel(this, FName(UDefectGameInstance::GetSectorNumber(this) == 1 ? UDefectGameInstance::SecondMap : UDefectGameInstance::ThirdMap));
    }
}

void ADEFECTPlayerController::RestartTrial()
{
    if (!CanLeaveTrial()) return;
    FName Map(*UGameplayStatics::GetCurrentLevelName(this, true));
    if (UDefectGameInstance* Session = GetGameInstance<UDefectGameInstance>())
    {
        if (UDefectGameInstance::GetSectorNumber(this) >= 2 && Session->HasPreviousSector())
            Map = FName(UDefectGameInstance::FirstMap);
        Session->ResetCampaign();
    }
    SetPause(false);
    UGameplayStatics::OpenLevel(this, Map);
}

void ADEFECTPlayerController::ExitTrial()
{
    if (!CanLeaveTrial()) return;
    UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

bool ADEFECTPlayerController::IsRussianLanguage() const
{
    const UDefectGameInstance* Session = GetGameInstance<UDefectGameInstance>();
    return Session && Session->IsRussianLanguage();
}

bool ADEFECTPlayerController::IsSoundMuted() const
{
    const UDefectGameInstance* Session = GetGameInstance<UDefectGameInstance>();
    return Session && Session->IsSoundMuted();
}

void ADEFECTPlayerController::ToggleLanguage()
{
    if (CanLeaveTrial()) SetRussianLanguage(!IsRussianLanguage());
}

void ADEFECTPlayerController::SetRussianLanguage(bool bRussian)
{
    if (UDefectGameInstance* Session = GetGameInstance<UDefectGameInstance>())
    {
        Session->SetRussianLanguage(bRussian);
        RefreshWorldLanguage();
    }
}

void ADEFECTPlayerController::ToggleSound()
{
    if (CanLeaveTrial())
        if (UDefectGameInstance* Session = GetGameInstance<UDefectGameInstance>())
            Session->SetSoundMuted(!Session->IsSoundMuted());
}

void ADEFECTPlayerController::RefreshWorldLanguage()
{
    const UDefectGameInstance* Session = GetGameInstance<UDefectGameInstance>();
    if (!Session || !GetWorld()) return;
    for (TActorIterator<ATextRenderActor> It(GetWorld()); It; ++It)
    {
        UTextRenderComponent* Sign = It->GetTextRender();
        if (!Sign) continue;
        const TWeakObjectPtr<UTextRenderComponent> Key(Sign);
        if (!OriginalSignText.Contains(Key)) OriginalSignText.Add(Key, Sign->Text.ToString());
        const FString& English = OriginalSignText.FindChecked(Key);
        if (UFont* Font = Session->GetSignFont()) Sign->SetFont(Font);
        Sign->SetText(FText::FromString(DefectText::Translate(*English, Session->IsRussianLanguage())));
    }
}
