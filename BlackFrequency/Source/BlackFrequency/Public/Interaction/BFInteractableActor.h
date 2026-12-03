#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/BFInteractable.h"
#include "BFInteractableActor.generated.h"

class UStaticMeshComponent;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBFOnInteracted, APawn*, InteractingPawn);

/**
 * Convenience base for placeable interactive props: a mesh, a prompt, an enabled flag,
 * a focus highlight (custom depth stencil, for a future outline post-process) and an
 * OnInteracted event that level scripting and the Horror Director can listen to.
 */
UCLASS(Abstract)
class BLACKFREQUENCY_API ABFInteractableActor : public AActor, public IBFInteractable
{
	GENERATED_BODY()

public:
	ABFInteractableActor();

	virtual bool CanInteract_Implementation(APawn* InteractingPawn) const override;
	virtual void Interact_Implementation(APawn* InteractingPawn) override;
	virtual FText GetInteractionPrompt_Implementation(APawn* InteractingPawn) const override;
	virtual void SetInteractionFocus_Implementation(bool bFocused) override;

	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Interaction")
	void SetInteractionEnabled(bool bEnabled) { bInteractionEnabled = bEnabled; }

	UPROPERTY(BlueprintAssignable, Category = "BlackFrequency|Interaction")
	FBFOnInteracted OnInteracted;

	UStaticMeshComponent* GetMesh() const { return Mesh; }

protected:
	/** Subclasses implement the actual behavior here; OnInteracted is broadcast afterwards. */
	virtual void HandleInteract(APawn* InteractingPawn) {}

	/** Plays Sound at this actor's location if it is set. */
	void PlayOptionalSound(USoundBase* Sound) const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Interaction")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Interaction")
	FText InteractionPrompt;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Interaction")
	bool bInteractionEnabled = true;

	/** Stencil value written while focused (0 = no highlight). */
	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Interaction", meta = (ClampMin = "0", ClampMax = "255"))
	int32 FocusStencilValue = 1;
};
