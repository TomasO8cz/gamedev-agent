#pragma once

#include "CoreMinimal.h"
#include "Interaction/BFInteractableActor.h"
#include "BFRadioPlaceholder.generated.h"

class UAudioComponent;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBFOnRadioPowerChanged, bool, bOn);

/**
 * PLACEHOLDER for the analog radio (Prompt 2). Only proves the interaction path: it toggles
 * power and loops an optional static sound. No tuning, signals or puzzles yet.
 */
UCLASS(Blueprintable)
class BLACKFREQUENCY_API ABFRadioPlaceholder : public ABFInteractableActor
{
	GENERATED_BODY()

public:
	ABFRadioPlaceholder();

	virtual FText GetInteractionPrompt_Implementation(APawn* InteractingPawn) const override;

	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Radio")
	void SetPowered(bool bOn);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Radio")
	bool IsPowered() const { return bPowered; }

	UPROPERTY(BlueprintAssignable, Category = "BlackFrequency|Radio")
	FBFOnRadioPowerChanged OnPowerChanged;

protected:
	virtual void HandleInteract(APawn* InteractingPawn) override;

	UPROPERTY(VisibleAnywhere, Category = "BlackFrequency|Radio")
	TObjectPtr<UAudioComponent> StaticAudio;

	/** Looping static. Optional: without it the radio is silent and only shows a message. */
	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Radio|Audio")
	TObjectPtr<USoundBase> StaticLoop;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Radio")
	bool bPowered = false;
};
