#include "Player/BFPlayerCharacter.h"

#include "BlackFrequency.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Core/BFGameUserSettings.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputActionValue.h"
#include "Interaction/BFInspectionComponent.h"
#include "Interaction/BFInteractionComponent.h"
#include "Interaction/BFItemInspectProxy.h"
#include "Inventory/BFInventoryComponent.h"
#include "Logic/BFMovementMath.h"
#include "Player/BFFlashlightComponent.h"
#include "Player/BFFootstepComponent.h"
#include "Player/BFHeadBobComponent.h"
#include "Player/BFInputConfig.h"
#include "Player/BFPlayerController.h"
#include "Player/BFVitalsComponent.h"
#include "Radio/BFRadioOperatorComponent.h"
#include "Radio/BFRadioReceiverComponent.h"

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

	FlashlightBeam = CreateDefaultSubobject<USpotLightComponent>(TEXT("FlashlightBeam"));
	FlashlightBeam->SetupAttachment(Camera);
	FlashlightBeam->SetRelativeLocation(FVector(10.0f, 18.0f, -12.0f)); // held low and to the right
	FlashlightBeam->SetInnerConeAngle(12.0f);
	FlashlightBeam->SetOuterConeAngle(26.0f);
	FlashlightBeam->SetAttenuationRadius(2500.0f);
	FlashlightBeam->SetVisibility(false);
	Flashlight = CreateDefaultSubobject<UBFFlashlightComponent>(TEXT("Flashlight"));

	HandheldRadio = CreateDefaultSubobject<UBFRadioReceiverComponent>(TEXT("HandheldRadio"));
	HandheldRadio->SetupAttachment(Camera);
	HandheldRadio->Sensitivity = 1.0f;
	HandheldRadio->Directivity = 0.6f;
	HandheldRadio->bHasTapeDeck = false;
	RadioOperator = CreateDefaultSubobject<UBFRadioOperatorComponent>(TEXT("RadioOperator"));

	Vitals = CreateDefaultSubobject<UBFVitalsComponent>(TEXT("Vitals"));
}

void ABFPlayerCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	Flashlight->SetLight(FlashlightBeam);
	RadioOperator->SetHandheld(HandheldRadio);
}

void ABFPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	CurrentEyeHeight = BaseEyeHeight;
	HeadBob->SetReferenceSpeed(WalkSpeed);
	HeadBob->OnFootPlant.AddUObject(Footsteps.Get(), &UBFFootstepComponent::HandleFootPlant);
	Inspection->OnInspectionStateChanged.AddDynamic(this, &ABFPlayerCharacter::HandleInspectionStateChanged);
	RadioOperator->OnOperatingChanged.AddUObject(this, &ABFPlayerCharacter::HandleOperatingChanged);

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
	Input->BindAction(Config->Flashlight, ETriggerEvent::Started, this, &ABFPlayerCharacter::HandleFlashlight);
	Input->BindAction(Config->FlashlightBrightness, ETriggerEvent::Started, this, &ABFPlayerCharacter::HandleFlashlightBrightness);
	Input->BindAction(Config->FlashlightCrank, ETriggerEvent::Started, this, &ABFPlayerCharacter::HandleCrankStarted);
	Input->BindAction(Config->FlashlightCrank, ETriggerEvent::Completed, this, &ABFPlayerCharacter::HandleCrankCompleted);
	Input->BindAction(Config->FlashlightCrank, ETriggerEvent::Canceled, this, &ABFPlayerCharacter::HandleCrankCompleted);
	Input->BindAction(Config->RadioToggle, ETriggerEvent::Started, this, &ABFPlayerCharacter::HandleRadioToggle);
	Input->BindAction(Config->RadioTune, ETriggerEvent::Triggered, this, &ABFPlayerCharacter::HandleRadioTune);
	Input->BindAction(Config->RadioMarkBearing, ETriggerEvent::Started, this, &ABFPlayerCharacter::HandleRadioMarkBearing);
	Input->BindAction(Config->RadioRespond, ETriggerEvent::Started, this, &ABFPlayerCharacter::HandleRadioRespond);
	Input->BindAction(Config->RadioPlayback, ETriggerEvent::Started, this, &ABFPlayerCharacter::HandleRadioPlayback);
}

// --- Input handlers -----------------------------------------------------------------------------

bool ABFPlayerCharacter::IsBodyLocked() const
{
	return Inspection->IsInspecting() || RadioOperator->IsOperating();
}

void ABFPlayerCharacter::HandleMove(const FInputActionValue& Value)
{
	if (IsBodyLocked())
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
	if (RadioOperator->IsOperating())
	{
		RadioOperator->EndOperating(); // E again steps away from the set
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
	else if (RadioOperator->IsOperating())
	{
		RadioOperator->EndOperating();
	}
}

void ABFPlayerCharacter::RefreshInteractionEnabled()
{
	Interaction->SetInteractionEnabled(!IsBodyLocked());
	if (IsBodyLocked())
	{
		LastMoveInput = FVector2D::ZeroVector;
		bWantsSprint = false;
	}
}

void ABFPlayerCharacter::HandleInspectionStateChanged(bool bIsInspecting)
{
	RefreshInteractionEnabled();
}

void ABFPlayerCharacter::HandleOperatingChanged(bool bOperating)
{
	RefreshInteractionEnabled();
}

void ABFPlayerCharacter::HandleFlashlight() { Flashlight->Toggle(); }
void ABFPlayerCharacter::HandleFlashlightBrightness() { Flashlight->CycleBrightness(); }
void ABFPlayerCharacter::HandleCrankStarted() { Flashlight->SetCranking(!Inspection->IsInspecting()); }
void ABFPlayerCharacter::HandleCrankCompleted() { Flashlight->SetCranking(false); }
void ABFPlayerCharacter::HandleRadioToggle() { RadioOperator->TogglePower(); }
void ABFPlayerCharacter::HandleRadioMarkBearing() { RadioOperator->MarkBearing(); }
void ABFPlayerCharacter::HandleRadioRespond() { RadioOperator->Respond(); }
void ABFPlayerCharacter::HandleRadioPlayback() { RadioOperator->CyclePlayback(); }

void ABFPlayerCharacter::HandleRadioTune(const FInputActionValue& Value)
{
	const float Steps = Value.Get<float>();
	if (!FMath::IsNearlyZero(Steps) && !Inspection->IsInspecting())
	{
		RadioOperator->Tune(FMath::Sign(Steps)); // one band step per wheel notch / pulse
	}
}

bool ABFPlayerCharacter::InspectInventoryItem(FName ItemId)
{
	const FBFItemData* Item = Inventory->FindItem(ItemId);
	FVector ViewLocation;
	FRotator ViewRotation;
	if (!Item || !GetController() || Inspection->IsInspecting())
	{
		return false;
	}
	GetController()->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FTransform Transform(ViewRotation, ViewLocation + ViewRotation.Vector() * 40.0f);
	ABFItemInspectProxy* Proxy = ABFItemInspectProxy::Spawn(GetWorld(), *Item, Transform);
	if (!Proxy || !Inspection->BeginInspection(Proxy))
	{
		if (Proxy)
		{
			Proxy->Destroy();
		}
		return false;
	}
	return true;
}

// --- Per-frame ----------------------------------------------------------------------------------

void ABFPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// A menu took the input context while the crank was held: its release never arrives.
	const ABFPlayerController* PC = Cast<ABFPlayerController>(GetController());
	if (Flashlight->IsCranking() && PC && PC->GetUIMode() != EBFUIMode::Gameplay)
	{
		Flashlight->SetCranking(false);
	}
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
