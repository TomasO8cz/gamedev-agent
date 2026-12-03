#include "Player/BFPlayerCharacter.h"

#include "BlackFrequency.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Core/BFGameUserSettings.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputActionValue.h"
#include "Interaction/BFInspectionComponent.h"
#include "Interaction/BFInteractionComponent.h"
#include "Inventory/BFInventoryComponent.h"
#include "Logic/BFMovementMath.h"
#include "Player/BFFootstepComponent.h"
#include "Player/BFHeadBobComponent.h"
#include "Player/BFInputConfig.h"
#include "Player/BFPlayerController.h"

ABFPlayerCharacter::ABFPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(34.0f, 88.0f);
	BaseEyeHeight = 64.0f;     // 152 cm above the floor when standing
	CrouchedEyeHeight = 42.0f; // relative to the crouched capsule centre

	// First person: the body yaws with the controller, the camera pitches.
	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->GetNavAgentPropertiesRef().bCanCrouch = true;
	Move->bCanWalkOffLedgesWhenCrouching = true;
	Move->MaxWalkSpeed = WalkSpeed;
	Move->MaxWalkSpeedCrouched = CrouchSpeed;
	Move->SetCrouchedHalfHeight(55.0f);
	// Responsive but weighty: quick to start, quick to stop, no ice-skating.
	Move->MaxAcceleration = 1600.0f;
	Move->BrakingDecelerationWalking = 2000.0f;
	Move->GroundFriction = 8.0f;
	Move->bOrientRotationToMovement = false;
	Move->JumpZVelocity = 0.0f; // no jumping in BLACK FREQUENCY

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.0f, 0.0f, BaseEyeHeight));
	Camera->bUsePawnControlRotation = true;
	Camera->SetFieldOfView(90.0f);

	Interaction = CreateDefaultSubobject<UBFInteractionComponent>(TEXT("Interaction"));
	Inspection = CreateDefaultSubobject<UBFInspectionComponent>(TEXT("Inspection"));
	Inventory = CreateDefaultSubobject<UBFInventoryComponent>(TEXT("Inventory"));
	HeadBob = CreateDefaultSubobject<UBFHeadBobComponent>(TEXT("HeadBob"));
	Footsteps = CreateDefaultSubobject<UBFFootstepComponent>(TEXT("Footsteps"));
}

void ABFPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	CurrentEyeHeight = BaseEyeHeight;
	HeadBob->SetReferenceSpeed(WalkSpeed);
	HeadBob->OnFootPlant.AddUObject(Footsteps.Get(), &UBFFootstepComponent::HandleFootPlant);
	Inspection->OnInspectionStateChanged.AddDynamic(this, &ABFPlayerCharacter::HandleInspectionStateChanged);

	if (UBFGameUserSettings* Settings = UBFGameUserSettings::Get())
	{
		SettingsChangedHandle = Settings->OnSettingsChanged.AddUObject(this, &ABFPlayerCharacter::ApplyUserSettings);
	}
	ApplyUserSettings();
}

void ABFPlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBFGameUserSettings* Settings = UBFGameUserSettings::Get())
	{
		Settings->OnSettingsChanged.Remove(SettingsChangedHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void ABFPlayerCharacter::ApplyUserSettings()
{
	const UBFGameUserSettings* Settings = UBFGameUserSettings::Get();
	if (!Settings)
	{
		return;
	}
	MouseSensitivity = Settings->GetMouseSensitivity();
	GamepadSensitivity = Settings->GetGamepadSensitivity();
	bInvertLookY = Settings->GetInvertLookY();
	Camera->SetFieldOfView(Settings->GetFieldOfView());
	HeadBob->SetIntensity(Settings->GetHeadBobIntensity());

	const bool bWasToggle = bToggleCrouch;
	bToggleCrouch = Settings->GetToggleCrouch();
	if (bWasToggle && !bToggleCrouch && bIsCrouched)
	{
		UnCrouch(); // switching to hold mode while toggled-crouched would leave the player stuck
	}
}

void ABFPlayerCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	if (ABFPlayerController* PC = Cast<ABFPlayerController>(GetController()))
	{
		PC->RefreshInputContexts();
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->ViewPitchMin = MinViewPitch;
			PC->PlayerCameraManager->ViewPitchMax = MaxViewPitch;
		}
	}
}

void ABFPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	ABFPlayerController* PC = Cast<ABFPlayerController>(GetController());
	const UBFInputConfig* Config = PC ? PC->GetInputConfig() : nullptr;
	if (!Input || !Config)
	{
		UE_LOG(LogBlackFrequency, Error, TEXT("BFPlayerCharacter needs an EnhancedInputComponent and a BFPlayerController with an input config."));
		return;
	}

	Input->BindAction(Config->Move, ETriggerEvent::Triggered, this, &ABFPlayerCharacter::HandleMove);
	Input->BindAction(Config->Move, ETriggerEvent::Completed, this, &ABFPlayerCharacter::HandleMoveCompleted);
	Input->BindAction(Config->LookMouse, ETriggerEvent::Triggered, this, &ABFPlayerCharacter::HandleLookMouse);
	Input->BindAction(Config->LookGamepad, ETriggerEvent::Triggered, this, &ABFPlayerCharacter::HandleLookGamepad);
	Input->BindAction(Config->Sprint, ETriggerEvent::Started, this, &ABFPlayerCharacter::HandleSprintStarted);
	Input->BindAction(Config->Sprint, ETriggerEvent::Completed, this, &ABFPlayerCharacter::HandleSprintCompleted);
	Input->BindAction(Config->Crouch, ETriggerEvent::Started, this, &ABFPlayerCharacter::HandleCrouchStarted);
	Input->BindAction(Config->Crouch, ETriggerEvent::Completed, this, &ABFPlayerCharacter::HandleCrouchCompleted);
	Input->BindAction(Config->Interact, ETriggerEvent::Started, this, &ABFPlayerCharacter::HandleInteract);
	Input->BindAction(Config->InspectBack, ETriggerEvent::Started, this, &ABFPlayerCharacter::HandleInspectBack);
}

// --- Input handlers -----------------------------------------------------------------------------

void ABFPlayerCharacter::HandleMove(const FInputActionValue& Value)
{
	if (Inspection->IsInspecting())
	{
		LastMoveInput = FVector2D::ZeroVector;
		return;
	}
	LastMoveInput = Value.Get<FVector2D>().GetClampedToMaxSize(1.0f);
	AddMovementInput(GetActorForwardVector(), LastMoveInput.Y);
	AddMovementInput(GetActorRightVector(), LastMoveInput.X);
}

void ABFPlayerCharacter::HandleMoveCompleted(const FInputActionValue& Value)
{
	LastMoveInput = FVector2D::ZeroVector;
}

void ABFPlayerCharacter::HandleLookMouse(const FInputActionValue& Value)
{
	if (ABFPlayerController* PC = Cast<ABFPlayerController>(GetController()))
	{
		PC->NotifyInputDevice(false);
	}
	ApplyLook(Value.Get<FVector2D>() * MouseLookScale * MouseSensitivity);
}

void ABFPlayerCharacter::HandleLookGamepad(const FInputActionValue& Value)
{
	if (ABFPlayerController* PC = Cast<ABFPlayerController>(GetController()))
	{
		PC->NotifyInputDevice(true);
	}
	const float DeltaSeconds = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.0f;
	ApplyLook(Value.Get<FVector2D>() * GamepadLookRate * GamepadSensitivity * DeltaSeconds);
}

void ABFPlayerCharacter::ApplyLook(const FVector2D& Delta)
{
	const float Pitch = bInvertLookY ? -Delta.Y : Delta.Y;
	if (Inspection->IsInspecting())
	{
		Inspection->AddInspectRotation(FVector2D(Delta.X, Pitch));
		return;
	}
	AddControllerYawInput(Delta.X);
	AddControllerPitchInput(Pitch);
}

void ABFPlayerCharacter::HandleSprintStarted()
{
	bWantsSprint = true;
	if (bIsCrouched)
	{
		UnCrouch(); // sprint is the natural "get up and run" input
	}
}

void ABFPlayerCharacter::HandleSprintCompleted()
{
	bWantsSprint = false;
}

void ABFPlayerCharacter::HandleCrouchStarted()
{
	if (bToggleCrouch && bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void ABFPlayerCharacter::HandleCrouchCompleted()
{
	if (!bToggleCrouch)
	{
		UnCrouch();
	}
}

void ABFPlayerCharacter::HandleInteract()
{
	if (Inspection->IsInspecting())
	{
		Inspection->ConfirmInspection();
		return;
	}
	Interaction->TryInteract();
}

void ABFPlayerCharacter::HandleInspectBack()
{
	if (Inspection->IsInspecting())
	{
		Inspection->CancelInspection();
	}
}

void ABFPlayerCharacter::HandleInspectionStateChanged(bool bIsInspecting)
{
	Interaction->SetInteractionEnabled(!bIsInspecting);
	if (bIsInspecting)
	{
		LastMoveInput = FVector2D::ZeroVector;
		bWantsSprint = false;
	}
}

// --- Per-frame ----------------------------------------------------------------------------------

void ABFPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateGait();
	UpdateCamera(DeltaSeconds);
}

void ABFPlayerCharacter::UpdateGait()
{
	BFLogic::FGaitInput In;
	In.InputMagnitude = static_cast<float>(LastMoveInput.Size());
	In.ForwardInput = static_cast<float>(LastMoveInput.Y);
	In.bWantsSprint = bWantsSprint;
	In.bIsCrouched = bIsCrouched;
	In.bIsOnGround = GetCharacterMovement()->IsMovingOnGround();

	const BFLogic::EGait LogicGait = BFLogic::SelectGait(In);
	Gait = ToBlueprintGait(LogicGait);

	BFLogic::FMovementSpeeds Speeds;
	Speeds.Walk = WalkSpeed;
	Speeds.Sprint = SprintSpeed;
	Speeds.Crouch = CrouchSpeed;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = BFLogic::SpeedForGait(LogicGait == BFLogic::EGait::Crouch ? BFLogic::EGait::Walk : LogicGait, Speeds);
	Move->MaxWalkSpeedCrouched = CrouchSpeed;

	HeadBob->SetGait(Gait);
}

void ABFPlayerCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	// The capsule centre just dropped; keep the camera where it was and let it ease down.
	CurrentEyeHeight += ScaledHalfHeightAdjust;
}

void ABFPlayerCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	CurrentEyeHeight -= ScaledHalfHeightAdjust;
}

void ABFPlayerCharacter::UpdateCamera(float DeltaSeconds)
{
	const float TargetEyeHeight = bIsCrouched ? CrouchedEyeHeight : BaseEyeHeight;
	CurrentEyeHeight = FMath::FInterpTo(CurrentEyeHeight, TargetEyeHeight, DeltaSeconds, EyeHeightInterpSpeed);

	const FVector2D Bob = HeadBob->GetCurrentOffset();
	Camera->SetRelativeLocation(FVector(0.0f, Bob.X, CurrentEyeHeight + Bob.Y));
}
