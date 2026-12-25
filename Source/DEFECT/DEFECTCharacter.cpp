// Copyright Epic Games, Inc. All Rights Reserved.

#include "DEFECTCharacter.h"
#include "DefectGameInstance.h"
#include "DefectTarget.h"
#include "DefectRobot.h"
#include "DefectAllyRelay.h"
#include "DefectScout.h"
#include "DefectTimedSwitch.h"
#include "GameFramework/PlayerController.h"
#include "DefectEnergyComponent.h"
#include "DefectHealthComponent.h"
#include "Engine/World.h"
#include "Components/InputComponent.h"
#include "InputCoreTypes.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "DEFECT.h"

ADEFECTCharacter::ADEFECTCharacter()
{
	ImplantEnergy = CreateDefaultSubobject<UDefectEnergyComponent>(TEXT("ImplantEnergy"));
    Health = CreateDefaultSubobject<UDefectHealthComponent>(TEXT("Health"));

    // Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);
	
	// Create the first person mesh that will be viewed only by this character's owner
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));

	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));

	// Create the Camera Component	
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Camera"));
	FirstPersonCameraComponent->SetupAttachment(FirstPersonMesh, FName("head"));
	FirstPersonCameraComponent->SetRelativeLocationAndRotation(FVector(-2.8f, 5.89f, 0.0f), FRotator(0.0f, 90.0f, -90.0f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
	FirstPersonCameraComponent->bEnableFirstPersonScale = true;
	FirstPersonCameraComponent->FirstPersonFieldOfView = 70.0f;
	FirstPersonCameraComponent->FirstPersonScale = 0.6f;

	// configure the character comps
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	GetCapsuleComponent()->SetCapsuleSize(34.0f, 96.0f);

	// Configure character movement
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;
}

void ADEFECTCharacter::BeginPlay()
{
    Super::BeginPlay();
    Health->OnDepleted.AddUObject(this, &ADEFECTCharacter::HandleDefeat);
    if (UDefectGameInstance* Session = GetGameInstance<UDefectGameInstance>())
    {
        if (UDefectGameInstance::GetSectorNumber(this) >= 2) Session->RestorePlayer(this);
        else Session->ResetCampaign();
    }
}

bool ADEFECTCharacter::IsDefeated() const
{
    return Health && Health->IsDepleted();
}

void ADEFECTCharacter::HandleDefeat()
{
    ReturnFromScout();
    StopJumping();
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    if (APlayerController* Player = Cast<APlayerController>(GetController()))
    {
        Player->SetPause(true);
    }
    UE_LOG(LogDEFECT, Display, TEXT("Trial failed: player health depleted"));
}

void ADEFECTCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{	
	// shortcut: fixed E key for the prototype; migrate to an Enhanced Input action before configurable controls.
    PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &ADEFECTCharacter::CaptureInput);
    PlayerInputComponent->BindKey(EKeys::Q, IE_Pressed, this, &ADEFECTCharacter::ReturnFromScout);
    PlayerInputComponent->BindKey(EKeys::F, IE_Pressed, this, &ADEFECTCharacter::CommandAlly);
    PlayerInputComponent->BindKey(EKeys::G, IE_Pressed, this, &ADEFECTCharacter::RecallAllies);
    PlayerInputComponent->BindKey(EKeys::T, IE_Pressed, this, &ADEFECTCharacter::ReleaseAimedAlly);
    // Prototype pulse, not a weapon system.
    PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ADEFECTCharacter::WeakenInput);

    // Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ADEFECTCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ADEFECTCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ADEFECTCharacter::MoveInput);

		// Looking/Aiming
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ADEFECTCharacter::LookInput);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ADEFECTCharacter::LookInput);
	}
	else
	{
		UE_LOG(LogDEFECT, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}


void ADEFECTCharacter::MoveInput(const FInputActionValue& Value)
{
	// get the Vector2D move axis
	FVector2D MovementVector = Value.Get<FVector2D>();

	// pass the axis values to the move input
	DoMove(MovementVector.X, MovementVector.Y);

}

void ADEFECTCharacter::LookInput(const FInputActionValue& Value)
{
	// get the Vector2D look axis
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// pass the axis values to the aim input
	DoAim(LookAxisVector.X, LookAxisVector.Y);

}

void ADEFECTCharacter::DoAim(float Yaw, float Pitch)
{
    if (IsDefeated()) return;
    if (ADefectScout* Scout = GetControlledScout())
    {
        Scout->LookScout(Yaw, Pitch);
        return;
    }
	if (GetController())
	{
		// pass the rotation inputs
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void ADEFECTCharacter::DoMove(float Right, float Forward)
{
    if (IsDefeated()) return;
    if (ADefectScout* Scout = GetControlledScout())
    {
        Scout->MoveScout(Right, Forward, GetWorld()->GetDeltaSeconds());
        return;
    }
	if (GetController())
	{
		// pass the move inputs
		AddMovementInput(GetActorRightVector(), Right);
		AddMovementInput(GetActorForwardVector(), Forward);
	}
}

void ADEFECTCharacter::DoJumpStart()
{
    if (IsDefeated()) return;
    if (GetControlledScout()) return;
	// pass Jump to the character
	Jump();
}

void ADEFECTCharacter::DoJumpEnd()
{
	// pass StopJumping to the character
	StopJumping();
}

namespace
{
    AActor* FindActorAlongRay(UWorld* World, const FVector& Start, const FVector& End, const AActor* IgnoredActor)
    {
        if (!World) return nullptr;
        FCollisionQueryParams QueryParams;
        QueryParams.AddIgnoredActor(IgnoredActor);
        FHitResult Hit;
        if (!World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, QueryParams))
        {
            return nullptr;
        }
        return Hit.GetActor();
    }

    ADefectTarget* FindTargetAlongRay(UWorld* World, const FVector& Start, const FVector& End, const AActor* IgnoredActor)
    {
        return Cast<ADefectTarget>(FindActorAlongRay(World, Start, End, IgnoredActor));
    }
}

bool ADEFECTCharacter::TryCaptureAlongRay(UWorld* World, const FVector& Start, const FVector& End, const AActor* IgnoredActor, UDefectEnergyComponent* Energy)
{
    ADefectTarget* Target = FindTargetAlongRay(World, Start, End, IgnoredActor);
    if (Energy && Energy->TryCapture(Target))
    {
        UE_LOG(LogDEFECT, Display, TEXT("Captured target: %s"), *GetNameSafe(Target));
        return true;
    }
    return false;
}

bool ADEFECTCharacter::TryWeakenAlongRay(UWorld* World, const FVector& Start, const FVector& End, const AActor* IgnoredActor)
{
    ADefectTarget* Target = FindTargetAlongRay(World, Start, End, IgnoredActor);
    if (Target && Target->ApplyWeakening())
    {
        UE_LOG(LogDEFECT, Display, TEXT("Weakened target: %s, integrity %d"), *GetNameSafe(Target), Target->GetIntegrity());
        return true;
    }
    return false;
}

AActor* ADEFECTCharacter::GetAimedActor() const
{
    if (IsDefeated() || GetControlledScout()) return nullptr;
    const FVector Start = FirstPersonCameraComponent->GetComponentLocation();
    return FindActorAlongRay(GetWorld(), Start, Start + FirstPersonCameraComponent->GetForwardVector() * 800.0f, this);
}

const ADefectTarget* ADEFECTCharacter::GetAimedTarget() const
{
    return Cast<ADefectTarget>(GetAimedActor());
}

ADefectAllyRelay* ADEFECTCharacter::GetAimedRelay() const
{
    return Cast<ADefectAllyRelay>(GetAimedActor());
}

void ADEFECTCharacter::CommandAlly()
{
    if (!ImplantEnergy || IsDefeated() || GetControlledScout()) return;
    AActor* Aimed = GetAimedActor();
    if (ADefectAllyRelay* Relay = Cast<ADefectAllyRelay>(Aimed))
    {
        if (ADefectRobot* Ally = ImplantEnergy->FindNearestAlly(Relay->GetActorLocation()))
        {
            const bool bAssigned = Relay->AssignRobot(Ally);
            if (bAssigned) UDefectGameInstance::PlayCue(this, EDefectSound::Relay);
            SetFeedback(bAssigned ? EDefectFeedback::Accepted : EDefectFeedback::Denied);
        }
        else
            SetFeedback(Relay->TryEmergencyOverride(ImplantEnergy) ? EDefectFeedback::Accepted : EDefectFeedback::Denied);
    }
    else if (ADefectRobot* Robot = Cast<ADefectRobot>(Aimed))
    {
        if (ImplantEnergy->OwnsAlly(Robot))
        {
            Robot->SetHoldingPosition(!Robot->IsHoldingPosition());
        }
    }
}

void ADEFECTCharacter::RecallAllies()
{
    if (!IsDefeated() && ImplantEnergy) ImplantEnergy->RecallAllies();
}

void ADEFECTCharacter::ReleaseAimedAlly()
{
    if (IsDefeated() || GetControlledScout() || !ImplantEnergy) return;
    if (ADefectRobot* Robot = Cast<ADefectRobot>(GetAimedActor()))
    {
        if (ImplantEnergy->ReleaseAlly(Robot))
        {
            UDefectGameInstance::PlayCue(this, EDefectSound::Destroy);
            SetFeedback(EDefectFeedback::Accepted);
        }
    }
}

EDefectFeedback ADEFECTCharacter::GetRecentFeedback() const
{
    return GetWorld() && GetWorld()->GetTimeSeconds() - FeedbackTime < 0.42 ? RecentFeedback : EDefectFeedback::None;
}

void ADEFECTCharacter::SetFeedback(EDefectFeedback Feedback)
{
    RecentFeedback = Feedback;
    FeedbackTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
    if (Feedback == EDefectFeedback::Denied) UDefectGameInstance::PlayCue(this, EDefectSound::Denied);
}

void ADEFECTCharacter::CaptureInput()
{
    if (IsDefeated()) return;
    if (ADefectScout* Scout = GetControlledScout())
    {
        SetFeedback(Scout->TryActivatePanel() ? EDefectFeedback::Accepted : EDefectFeedback::Denied);
        return;
    }
    const FVector Start = FirstPersonCameraComponent->GetComponentLocation();
    const FVector End = Start + FirstPersonCameraComponent->GetForwardVector() * 800.0f;
    AActor* Aimed = FindActorAlongRay(GetWorld(), Start, End, this);
    if (ADefectAllyRelay* Relay = Cast<ADefectAllyRelay>(Aimed))
    {
        SetFeedback(Relay->TryManualOverride(ImplantEnergy) ? EDefectFeedback::Accepted : EDefectFeedback::Denied);
        return;
    }
    ADefectTarget* Target = Cast<ADefectTarget>(Aimed);
    if (ADefectScout* Scout = Cast<ADefectScout>(Target))
    {
        SetFeedback(StartScoutControl(Scout) ? EDefectFeedback::Accepted : EDefectFeedback::Denied);
        return;
    }
    if (TryCaptureAlongRay(GetWorld(), Start, End, this, ImplantEnergy))
    {
        if (ADefectTimedSwitch* Switch = Cast<ADefectTimedSwitch>(Target))
            ActiveInterference = Switch;
        SetFeedback(EDefectFeedback::Accepted);
    }
    else SetFeedback(EDefectFeedback::Denied);
}

void ADEFECTCharacter::WeakenInput()
{
    if (IsDefeated()) return;
    if (GetControlledScout()) return;
    const FVector Start = FirstPersonCameraComponent->GetComponentLocation();
    const FVector End = Start + FirstPersonCameraComponent->GetForwardVector() * 800.0f;
    UDefectGameInstance::PlayCue(this, EDefectSound::Pulse);
    const bool bHit = TryWeakenAlongRay(GetWorld(), Start, End, this);
    SetFeedback(bHit ? EDefectFeedback::Hit : EDefectFeedback::Pulse);
}

bool ADEFECTCharacter::StartScoutControl(ADefectScout* Scout)
{
    APlayerController* Player = Cast<APlayerController>(GetController());
    if (IsDefeated() || !Player || !Player->PlayerCameraManager || !IsValid(Scout) || GetControlledScout()) return false;
    if (!Scout->IsCaptured() && !ImplantEnergy->TryCapture(Scout)) return false;

    ControlledScout = Scout;
    Scout->OnDestroyed.AddDynamic(this, &ADEFECTCharacter::OnScoutDestroyed);
    GetCharacterMovement()->StopMovementImmediately();
    StopJumping();
    FirstPersonMesh->SetVisibility(false, true);
    GetMesh()->SetOwnerNoSee(false);
    Player->SetViewTarget(Scout);
    UE_LOG(LogDEFECT, Display, TEXT("Scout connection started: %s"), *GetNameSafe(Scout));
    return true;
}

ADefectScout* ADEFECTCharacter::GetControlledScout() const
{
    return IsValid(ControlledScout) ? ControlledScout.Get() : nullptr;
}

void ADEFECTCharacter::ReturnFromScout()
{
    if (!ControlledScout) return;
    if (IsValid(ControlledScout))
    {
        ControlledScout->OnDestroyed.RemoveDynamic(this, &ADEFECTCharacter::OnScoutDestroyed);
    }
    ControlledScout = nullptr;
    FirstPersonMesh->SetVisibility(true, true);
    GetMesh()->SetOwnerNoSee(true);
    if (APlayerController* Player = Cast<APlayerController>(GetController()))
    {
        Player->SetViewTarget(this);
    }
    UE_LOG(LogDEFECT, Display, TEXT("Scout connection ended"));
}

void ADEFECTCharacter::OnScoutDestroyed(AActor* DestroyedActor)
{
    ReturnFromScout();
}

const ADefectTimedSwitch* ADEFECTCharacter::GetActiveInterference() const
{
    const ADefectTimedSwitch* Switch = ActiveInterference.Get();
    return Switch && Switch->IsInterferenceActive() ? Switch : nullptr;
}
