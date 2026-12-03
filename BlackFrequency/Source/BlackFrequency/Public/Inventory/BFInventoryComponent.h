#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Inventory/BFItemTypes.h"
#include "SaveSystem/BFSaveParticipant.h"
#include "BFInventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FBFOnInventoryChanged);

/**
 * Slot-limited inventory with stacking, plus an unlimited key pouch for key and quest items
 * (so story progress can never be blocked by a full inventory). Item effects are delegated to
 * IBFItemUser components on the owner. Rules: Logic/BFInventoryRules.h.
 */
UCLASS(ClassGroup = (BlackFrequency), meta = (BlueprintSpawnableComponent))
class BLACKFREQUENCY_API UBFInventoryComponent : public UActorComponent, public IBFSaveParticipant
{
	GENERATED_BODY()

public:
	/** Adds Quantity of Item. All-or-nothing: returns false and changes nothing if it doesn't fit. */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Inventory")
	bool AddItem(const FBFItemData& Item, int32 Quantity = 1);

	/** Removes up to Quantity from slots and the key pouch; returns the amount removed. */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Inventory")
	int32 RemoveItem(FName ItemId, int32 Quantity = 1);

	/** Uses one ItemId through the owner's IBFItemUser components. Posts a message on failure. */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Inventory")
	bool UseItem(FName ItemId);

	/** Whether UseItem would currently succeed (for greying out the Use action). */
	bool CanUseItem(FName ItemId, FText& OutReason) const;

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Inventory")
	bool HasItem(FName ItemId) const { return GetItemCount(ItemId) > 0; }

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Inventory")
	int32 GetItemCount(FName ItemId) const;

	/** Definition of a carried item, or nullptr. */
	const FBFItemData* FindItem(FName ItemId) const;

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Inventory")
	const TArray<FBFInventorySlot>& GetSlots() const { return Slots; }

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Inventory")
	const TArray<FBFInventorySlot>& GetKeyItems() const { return KeyItems; }

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Inventory")
	int32 GetCapacity() const { return Capacity; }

	UPROPERTY(BlueprintAssignable, Category = "BlackFrequency|Inventory")
	FBFOnInventoryChanged OnInventoryChanged;

	virtual int32 GetLoadOrder() const override { return 30; }
	virtual void WriteSaveData(UBFSaveGame& Save) const override;
	virtual void ReadSaveData(const UBFSaveGame& Save) override;

protected:
	/** Number of normal slots. Each slot holds one item type up to its MaxStack. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Inventory", meta = (ClampMin = "1"))
	int32 Capacity = 8;

	UPROPERTY(VisibleInstanceOnly, Category = "BlackFrequency|Inventory")
	TArray<FBFInventorySlot> Slots;

	UPROPERTY(VisibleInstanceOnly, Category = "BlackFrequency|Inventory")
	TArray<FBFInventorySlot> KeyItems;

private:
	class IBFItemUser* FindUserFor(const FBFItemData& Item) const;
	static bool AddToList(TArray<FBFInventorySlot>& List, const FBFItemData& Item, int32 Quantity, int32 SlotLimit);
};
