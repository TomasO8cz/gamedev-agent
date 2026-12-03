#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BFInteractable.generated.h"

class APawn;

UINTERFACE(MinimalAPI, Blueprintable)
class UBFInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Anything the player can use with the Interact action. Implement in C++ (override the
 * *_Implementation functions) or in Blueprint. The player never knows concrete types: it
 * only talks to this interface through UBFInteractionComponent.
 */
class BLACKFREQUENCY_API IBFInteractable
{
	GENERATED_BODY()

public:
	/** False hides the prompt and ignores the Interact action. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "BlackFrequency|Interaction")
	bool CanInteract(APawn* InteractingPawn) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "BlackFrequency|Interaction")
	void Interact(APawn* InteractingPawn);

	/** Verb shown next to the input glyph, e.g. "Open", "Turn lights off". */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "BlackFrequency|Interaction")
	FText GetInteractionPrompt(APawn* InteractingPawn) const;

	/** Called when the player starts or stops looking at this object. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "BlackFrequency|Interaction")
	void SetInteractionFocus(bool bFocused);
};
