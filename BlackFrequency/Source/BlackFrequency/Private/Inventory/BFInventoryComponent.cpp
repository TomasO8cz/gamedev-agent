#include "Inventory/BFInventoryComponent.h"

bool UBFInventoryComponent::AddItem(const FBFItemData& Item, int32 Quantity)
{
	if (!Item.IsValid() || Quantity <= 0)
	{
		return false;
	}
	const int32 MaxStack = FMath::Max(1, Item.MaxStack);

	// First check that everything fits, so a failed add leaves the inventory untouched.
	int32 Room = 0;
	for (const FBFInventorySlot& Slot : Slots)
	{
		if (Slot.Item.ItemId == Item.ItemId)
		{
			Room += MaxStack - Slot.Quantity;
		}
	}
	Room += (Capacity - Slots.Num()) * MaxStack;
	if (Room < Quantity)
	{
		return false;
	}

	int32 Remaining = Quantity;
	for (FBFInventorySlot& Slot : Slots)
	{
		if (Remaining > 0 && Slot.Item.ItemId == Item.ItemId && Slot.Quantity < MaxStack)
		{
			const int32 Added = FMath::Min(Remaining, MaxStack - Slot.Quantity);
			Slot.Quantity += Added;
			Remaining -= Added;
		}
	}
	while (Remaining > 0)
	{
		FBFInventorySlot& Slot = Slots.AddDefaulted_GetRef();
		Slot.Item = Item;
		Slot.Quantity = FMath::Min(Remaining, MaxStack);
		Remaining -= Slot.Quantity;
	}

	OnInventoryChanged.Broadcast();
	return true;
}

int32 UBFInventoryComponent::RemoveItem(FName ItemId, int32 Quantity)
{
	int32 Removed = 0;
	for (int32 Index = Slots.Num() - 1; Index >= 0 && Removed < Quantity; --Index)
	{
		FBFInventorySlot& Slot = Slots[Index];
		if (Slot.Item.ItemId != ItemId)
		{
			continue;
		}
		const int32 Taken = FMath::Min(Slot.Quantity, Quantity - Removed);
		Slot.Quantity -= Taken;
		Removed += Taken;
		if (Slot.Quantity <= 0)
		{
			Slots.RemoveAt(Index);
		}
	}
	if (Removed > 0)
	{
		OnInventoryChanged.Broadcast();
	}
	return Removed;
}

int32 UBFInventoryComponent::GetItemCount(FName ItemId) const
{
	int32 Count = 0;
	for (const FBFInventorySlot& Slot : Slots)
	{
		if (Slot.Item.ItemId == ItemId)
		{
			Count += Slot.Quantity;
		}
	}
	return Count;
}
