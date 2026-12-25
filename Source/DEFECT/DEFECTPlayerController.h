// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DEFECTPlayerController.generated.h"

class UInputMappingContext;
class UUserWidget;
class UTextRenderComponent;

/**
 *  Simple first person Player Controller
 *  Manages the input mapping context.
 *  Overrides the Player Camera Manager class.
 */
UCLASS(abstract, config="Game")
class DEFECT_API ADEFECTPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:

	/** Constructor */
	ADEFECTPlayerController();

    UFUNCTION(BlueprintCallable, Category="Trial")
    void ToggleTrialPause();

    UFUNCTION(BlueprintCallable, Category="Trial")
    void RestartTrial();

    UFUNCTION(BlueprintCallable, Category="Trial")
    void ContinueTrial();

    UFUNCTION(BlueprintPure, Category="Trial")
    bool CanContinueTrial() const;

    UFUNCTION(BlueprintPure, Category="Trial")
    bool IsTransitioning() const { return bTransitionPending; }

    UFUNCTION(BlueprintPure, Category="Trial")
    float GetTransitionAlpha() const;

    UFUNCTION(BlueprintPure, Category="Trial")
    float GetArrivalFadeAlpha() const;

    virtual void TickActor(float DeltaTime, ELevelTick TickType, FActorTickFunction& ThisTickFunction) override;

    UFUNCTION(BlueprintCallable, Category="Trial")
    void ExitTrial();
    UFUNCTION(BlueprintCallable, Category="Settings")
    void ToggleLanguage();
    UFUNCTION(BlueprintCallable, Category="Settings")
    void SetRussianLanguage(bool bRussian);
    UFUNCTION(BlueprintPure, Category="Settings")
    bool IsRussianLanguage() const;
    UFUNCTION(BlueprintCallable, Category="Settings")
    void ToggleSound();
    UFUNCTION(BlueprintPure, Category="Settings")
    bool IsSoundMuted() const;

    UFUNCTION(BlueprintPure, Category="Trial")
    bool CanLeaveTrial() const;

private:
    TMap<TWeakObjectPtr<UTextRenderComponent>, FString> OriginalSignText;
    void RefreshWorldLanguage();
    static constexpr double TransitionDuration = 1.4;
    static constexpr double ArrivalFadeDuration = 0.65;
    bool bTransitionPending = false;
    bool bTravelRequested = false;
    double TransitionStart = 0.0;
    double ArrivalFadeStart = -1.0;

protected:

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** If true, the player will use UMG touch controls even if not playing on mobile platforms */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Input mapping context setup */
	virtual void SetupInputComponent() override;

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;
};
