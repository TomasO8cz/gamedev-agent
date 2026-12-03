#pragma once

#include "CoreMinimal.h"
#include "Inventory/BFItemTypes.h"
#include "UObject/Interface.h"
#include "BFItemUser.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBFItemUser : public UInterface
{
	GENERATED_BODY()
};

/**
 * Implemented by components on the inventory owner that give items their effect
 * (flashlight: batteries; vitals: medical; radio operator: tapes, handheld radio).
 * UBFInventoryComponent::UseItem asks each in turn. Adding a new item effect never
 * requires editing the inventory.
 */
class BLACKFREQUENCY_API IBFItemUser
{
	GENERATED_BODY()

public:
	/** True if this component is responsible for the item's UseType. */
	virtual bool HandlesItem(const FBFItemData& Item) const { return false; }

	/** Whether it can be used right now; OutReason is shown to the player when not. */
	virtual bool CanUseItem(const FBFItemData& Item, FText& OutReason) const { return true; }

	/** Applies the effect. Return false if nothing happened (the item is then not consumed). */
	virtual bool UseItem(const FBFItemData& Item) { return false; }
};
