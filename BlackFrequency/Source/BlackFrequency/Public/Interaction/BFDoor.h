#pragma once

#include "CoreMinimal.h"
#include "Interaction/BFInteractableActor.h"
#include "BFDoor.generated.h"

class USceneComponent;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBFOnDoorStateChanged, ABFDoor*, Door, bool, bOpen);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBFOnDoorLockedAttempt, ABFDoor*, Door);

/**
 * Hinged door. The actor origin is the hinge; the leaf extends along local +X and swings
 * away from whoever opens it. Can be locked, optionally unlocked by an inventory key item.
 * Rules live in Logic/BFDoorMath.h.
 */
UCLASS(Blueprintable)
class BLACKFREQUENCY_API ABFDoor : public ABFInteractableActor
{
	GENERATED_BODY()

public:
	ABFDoor();

	virtual void Tick(float DeltaSeconds) override;
	virtual FText GetInteractionPrompt_Implementation(APawn* InteractingPawn) const override;

	/** Opens away from Opener (or towards the default side if Opener is null). */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Door")
	void OpenDoor(AActor* Opener);

	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Door")
	void CloseDoor();

	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Door")
	void SetLocked(bool bNewLocked);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Door")
	bool IsLocked() const { return bLocked; }

	/** True when open or opening. */
	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Door")
	bool IsOpenOrOpening() const { return !FMath::IsNearlyZero(TargetAngle); }

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Door")
	float GetCurrentAngle() const { return CurrentAngle; }

	UPROPERTY(BlueprintAssignable, Category = "BlackFrequency|Door")
	FBFOnDoorStateChanged OnDoorStateChanged;

	/** Someone tried a locked door without the key (Horror Director / AI hook). */
	UPROPERTY(BlueprintAssignable, Category = "BlackFrequency|Door")
	FBFOnDoorLockedAttempt OnLockedAttempt;

protected:
	virtual void HandleInteract(APawn* InteractingPawn) override;
	virtual void OnConstruction(const FTransform& Transform) override;

	void ApplyAngle();

	/** Root. Place the actor so this sits on the door frame's hinge line. */
	UPROPERTY(VisibleAnywhere, Category = "BlackFrequency|Door")
	TObjectPtr<USceneComponent> Hinge;

	/** Rotates about local Z; the leaf mesh hangs off it and can be offset freely. */
	UPROPERTY(VisibleAnywhere, Category = "BlackFrequency|Door")
	TObjectPtr<USceneComponent> LeafPivot;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Door", meta = (ClampMin = "10", ClampMax = "180"))
	float OpenAngle = 95.0f;

	/** Degrees per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Door", meta = (ClampMin = "1"))
	float SwingSpeed = 140.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Door")
	bool bLocked = false;

	/** Item that unlocks this door when the player interacts while carrying it. None = no key. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Door")
	FName RequiredKeyItemId;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Door|Audio")
	TObjectPtr<USoundBase> OpenSound;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Door|Audio")
	TObjectPtr<USoundBase> CloseSound;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Door|Audio")
	TObjectPtr<USoundBase> LockedSound;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Door|Audio")
	TObjectPtr<USoundBase> UnlockSound;

private:
	float CurrentAngle = 0.0f;
	float TargetAngle = 0.0f;
};
