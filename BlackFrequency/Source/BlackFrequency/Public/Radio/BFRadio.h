#pragma once

#include "CoreMinimal.h"
#include "Interaction/BFInteractableActor.h"
#include "BFRadio.generated.h"

class UBFRadioReceiverComponent;

/**
 * The station's fixed radio set: more sensitive than the handheld, omnidirectional, and has a
 * tape deck for recordings. Interacting hands control to the player's UBFRadioOperatorComponent
 * (the player stands still and works the dial until they step away).
 */
UCLASS(Blueprintable)
class BLACKFREQUENCY_API ABFRadio : public ABFInteractableActor
{
	GENERATED_BODY()

public:
	ABFRadio();

	virtual bool CanInteract_Implementation(APawn* InteractingPawn) const override;
	virtual FText GetInteractionPrompt_Implementation(APawn* InteractingPawn) const override;

	UBFRadioReceiverComponent* GetReceiver() const { return Receiver; }

	/** Max distance (cm) between the operator and the set before operating ends. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Radio", meta = (ClampMin = "50"))
	float OperatingRange = 220.0f;

protected:
	virtual void HandleInteract(APawn* InteractingPawn) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Radio")
	TObjectPtr<UBFRadioReceiverComponent> Receiver;
};
