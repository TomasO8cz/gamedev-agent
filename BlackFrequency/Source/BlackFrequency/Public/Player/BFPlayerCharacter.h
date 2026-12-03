#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Player/BFMovementTypes.h"
#include "BFPlayerCharacter.generated.h"

class UBFFlashlightComponent;
class UBFFootstepComponent;
class UBFHeadBobComponent;
class UBFInspectionComponent;
class UBFInteractionComponent;
class UBFInventoryComponent;
class UBFRadioOperatorComponent;
class UBFRadioReceiverComponent;
class UBFVitalsComponent;
class UCameraComponent;
class USpotLightComponent;
struct FInputActionValue;

/**
 * First-person player body: movement, camera, and the components that give it abilities.
 * It binds input to generic verbs only (move, look, interact...). It never references doors,
 * switches or other concrete world objects - those go through IBFInteractable.
 */
UCLASS()
class BLACKFREQUENCY_API ABFPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ABFPlayerCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void PostInitializeComponents() override;
	virtual void PawnClientRestart() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	/** Re-reads sensitivity, FOV, head bob and crouch mode from UBFGameUserSettings. */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Player")
	void ApplyUserSettings();

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Player")
	EBFMovementGait GetGait() const { return Gait; }

	UCameraComponent* GetCamera() const { return Camera; }
	UBFInteractionComponent* GetInteraction() const { return Interaction; }
	UBFInspectionComponent* GetInspection() const { return Inspection; }
	UBFInventoryComponent* GetInventory() const { return Inventory; }
	UBFFlashlightComponent* GetFlashlight() const { return Flashlight; }
	UBFRadioOperatorComponent* GetRadioOperator() const { return RadioOperator; }
	UBFVitalsComponent* GetVitals() const { return Vitals; }

	/** Shows an inventory item in the inspection view (from the inventory screen). */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Player")
	bool InspectInventoryItem(FName ItemId);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// Input handlers - generic verbs only.
	void HandleMove(const FInputActionValue& Value);
	void HandleMoveCompleted(const FInputActionValue& Value);
	void HandleLookMouse(const FInputActionValue& Value);
	void HandleLookGamepad(const FInputActionValue& Value);
	void HandleSprintStarted();
	void HandleSprintCompleted();
	void HandleCrouchStarted();
	void HandleCrouchCompleted();
	void HandleInteract();
	void HandleInspectBack();
	void HandleFlashlight();
	void HandleFlashlightBrightness();
	void HandleCrankStarted();
	void HandleCrankCompleted();
	void HandleRadioToggle();
	void HandleRadioTune(const FInputActionValue& Value);
	void HandleRadioMarkBearing();
	void HandleRadioRespond();
	void HandleRadioPlayback();

	UFUNCTION()
	void HandleInspectionStateChanged(bool bIsInspecting);

	void HandleOperatingChanged(bool bOperating);
	/** Movement and look-around are suspended while inspecting or operating a station radio. */
	bool IsBodyLocked() const;
	void RefreshInteractionEnabled();

	void ApplyLook(const FVector2D& Delta);
	void UpdateGait();
	void UpdateCamera(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Player")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Player")
	TObjectPtr<UBFInteractionComponent> Interaction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Player")
	TObjectPtr<UBFInspectionComponent> Inspection;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Player")
	TObjectPtr<UBFInventoryComponent> Inventory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Player")
	TObjectPtr<UBFHeadBobComponent> HeadBob;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Player")
	TObjectPtr<UBFFootstepComponent> Footsteps;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Player")
	TObjectPtr<USpotLightComponent> FlashlightBeam;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Player")
	TObjectPtr<UBFFlashlightComponent> Flashlight;

	/** The handheld radio; points where the camera looks (directional antenna). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Player")
	TObjectPtr<UBFRadioReceiverComponent> HandheldRadio;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Player")
	TObjectPtr<UBFRadioOperatorComponent> RadioOperator;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Player")
	TObjectPtr<UBFVitalsComponent> Vitals;

	// --- Tuning -----------------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Movement", meta = (ClampMin = "10"))
	float WalkSpeed = 250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Movement", meta = (ClampMin = "10"))
	float SprintSpeed = 430.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Movement", meta = (ClampMin = "10"))
	float CrouchSpeed = 140.0f;

	/** How quickly the eye height follows crouch/stand changes. */
	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Camera", meta = (ClampMin = "1"))
	float EyeHeightInterpSpeed = 12.0f;

	/** Look input units per second at full stick deflection and sensitivity 1. */
	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Camera", meta = (ClampMin = "1"))
	float GamepadLookRate = 60.0f;

	/** Multiplier on raw mouse delta at sensitivity 1. Tune in PIE (see KNOWN_LIMITATIONS.md). */
	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Camera", meta = (ClampMin = "0.01"))
	float MouseLookScale = 1.0f;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Camera")
	float MinViewPitch = -80.0f;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Camera")
	float MaxViewPitch = 80.0f;

private:
	FVector2D LastMoveInput = FVector2D::ZeroVector;
	bool bWantsSprint = false;
	bool bToggleCrouch = false;
	float MouseSensitivity = 1.0f;
	float GamepadSensitivity = 1.0f;
	bool bInvertLookY = false;
	float CurrentEyeHeight = 0.0f;
	EBFMovementGait Gait = EBFMovementGait::Idle;
	FDelegateHandle SettingsChangedHandle;
};
