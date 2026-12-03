#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Inventory/BFItemTypes.h"
#include "BFInventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FBFOnInventoryChanged);

/**
 * MINIMAL inventory for the Prompt 1 prototype: slot-limited storage with stacking so
 * pickups and keyed doors work. Item use, inspection from the inventory, batteries and
 * saving are Prompt 2 scope.
 */
UCLASS(ClassGroup = (BlackFrequency), meta = (BlueprintSpawnableComponent))
class BLACKFREQUENCY_API UBFInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Adds Quantity of Item. All-or-nothing: returns false and changes nothing if it doesn't fit. */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Inventory")
	bool AddItem(const FBFItemData& Item, int32 Quantity = 1);

	/** Removes up to Quantity; returns the amount actually removed. */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Inventory")
	int32 RemoveItem(FName ItemId, int32 Quantity = 1);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Inventory")
	bool HasItem(FName ItemId) const { return GetItemCount(ItemId) > 0; }

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Inventory")
	int32 GetItemCount(FName ItemId) const;

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Inventory")
	const TArray<FBFInventorySlot>& GetSlots() const { return Slots; }

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Inventory")
	int32 GetCapacity() const { return Capacity; }

	UPROPERTY(BlueprintAssignable, Category = "BlackFrequency|Inventory")
	FBFOnInventoryChanged OnInventoryChanged;

protected:
	/** Number of slots. Each slot holds one item type up to its MaxStack. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Inventory", meta = (ClampMin = "1"))
	int32 Capacity = 8;

	UPROPERTY(VisibleInstanceOnly, Category = "BlackFrequency|Inventory")
	TArray<FBFInventorySlot> Slots;
};
