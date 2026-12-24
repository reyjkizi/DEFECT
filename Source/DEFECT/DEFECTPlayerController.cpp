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
#include "DEFECTCharacter.h"
#include "Components/InputComponent.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

ADEFECTPlayerController::ADEFECTPlayerController()
{
	// set the player camera manager class
	PlayerCameraManagerClass = ADEFECTCameraManager::StaticClass();
}

void ADEFECTPlayerController::BeginPlay()
{
	Super::BeginPlay();

	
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

void ADEFECTPlayerController::RestartTrial()
{
    if (!CanLeaveTrial()) return;
    SetPause(false);
    UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}

void ADEFECTPlayerController::ExitTrial()
{
    if (!CanLeaveTrial()) return;
    UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}
