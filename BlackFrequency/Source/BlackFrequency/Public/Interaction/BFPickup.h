#pragma once

#include "CoreMinimal.h"
#include "Interaction/BFInspectable.h"
#include "Interaction/BFInteractableActor.h"
#include "Inventory/BFItemTypes.h"
#include "BFPickup.generated.h"

class USoundBase;

/**
 * World item. Interacting opens inspection (if the pawn has a UBFInspectionComponent);
 * confirming adds the item to the pawn's UBFInventoryComponent and removes the actor.
 */
UCLASS(Blueprintable)
class BLACKFREQUENCY_API ABFPickup : public ABFInteractableActor, public IBFInspectable
{
	GENERATED_BODY()

public:
	ABFPickup();

	virtual FText GetInteractionPrompt_Implementation(APawn* InteractingPawn) const override;

	virtual FText GetInspectionTitle_Implementation() const override { return Item.DisplayName; }
	virtual FText GetInspectionDescription_Implementation() const override { return Item.Description; }
	virtual bool CanBeTaken_Implementation() const override { return true; }
	virtual void OnInspectionFinished_Implementation(APawn* InspectingPawn, bool bTaken) override;

	/** Used by code that spawns pickups at runtime (the test station). */
	void SetItem(const FBFItemData& NewItem, int32 NewQuantity = 1);

	const FBFItemData& GetItem() const { return Item; }

protected:
	virtual void HandleInteract(APawn* InteractingPawn) override;

	/** Adds the item to InteractingPawn's inventory; destroys this actor on success. */
	bool TryTake(APawn* InteractingPawn);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Pickup")
	FBFItemData Item;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Pickup", meta = (ClampMin = "1"))
	int32 Quantity = 1;

	/** False = take immediately without the inspection view. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Pickup")
	bool bInspectBeforeTaking = true;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Pickup|Audio")
	TObjectPtr<USoundBase> PickupSound;
};
