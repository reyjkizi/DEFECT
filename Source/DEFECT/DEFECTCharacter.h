// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "DEFECTCharacter.generated.h"

enum class EDefectFeedback : uint8 { None, Pulse, Hit, Accepted, Denied };

class UInputComponent;
class UDefectEnergyComponent;
class UDefectHealthComponent;
class ADefectTarget;
class ADefectAllyRelay;
class ADefectScout;
class ADefectTimedSwitch;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A basic first person character
 */
UCLASS(abstract)
class ADEFECTCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Pawn mesh: first person view (arms; seen only by self) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* FirstPersonMesh;

	/** First person camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCameraComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
    TObjectPtr<UDefectEnergyComponent> ImplantEnergy;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
    TObjectPtr<UDefectHealthComponent> Health;

    void HandleDefeat();
    EDefectFeedback RecentFeedback = EDefectFeedback::None;
    double FeedbackTime = -10.0;
    void SetFeedback(EDefectFeedback Feedback);

    UPROPERTY()
    TObjectPtr<ADefectScout> ControlledScout;

    TWeakObjectPtr<ADefectTimedSwitch> ActiveInterference;

    UFUNCTION()
    void OnScoutDestroyed(AActor* DestroyedActor);

protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	class UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	class UInputAction* MouseLookAction;
	
public:
	ADEFECTCharacter();

    UFUNCTION(BlueprintPure, Category="Health")
    bool IsDefeated() const;
    UDefectHealthComponent* GetHealth() const { return Health; }
    EDefectFeedback GetRecentFeedback() const;
    virtual void BeginPlay() override;
    UDefectEnergyComponent* GetImplantEnergy() const { return ImplantEnergy; }
    AActor* GetAimedActor() const;
    const ADefectTarget* GetAimedTarget() const;

    UFUNCTION(BlueprintPure, Category="Input")
    ADefectAllyRelay* GetAimedRelay() const;

    UFUNCTION(BlueprintCallable, Category="Input")
    void CommandAlly();

    UFUNCTION(BlueprintCallable, Category="Input")
    void CaptureInput();

    UFUNCTION(BlueprintCallable, Category="Input")
    void RecallAllies();

    UFUNCTION(BlueprintCallable, Category="Input")
    void ReleaseAimedAlly();
    bool StartScoutControl(ADefectScout* Scout);
    void ReturnFromScout();
    ADefectScout* GetControlledScout() const;
    const ADefectTimedSwitch* GetActiveInterference() const;
    static bool TryCaptureAlongRay(UWorld* World, const FVector& Start, const FVector& End, const AActor* IgnoredActor, UDefectEnergyComponent* Energy);
    static bool TryWeakenAlongRay(UWorld* World, const FVector& Start, const FVector& End, const AActor* IgnoredActor);

protected:

	/** Called from Input Actions for movement input */
	void MoveInput(const FInputActionValue& Value);

	/** Called from Input Actions for looking input */
	void LookInput(const FInputActionValue& Value);

    void WeakenInput();

	/** Handles aim inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoAim(float Yaw, float Pitch);

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles jump start inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump end inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

protected:

	/** Set up input action bindings */
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;
	

public:

	/** Returns the first person mesh **/
	USkeletalMeshComponent* GetFirstPersonMesh() const { return FirstPersonMesh; }

	/** Returns first person camera component **/
	UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }

};
