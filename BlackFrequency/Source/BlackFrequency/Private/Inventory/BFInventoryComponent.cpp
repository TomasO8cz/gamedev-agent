#include "Inventory/BFInventoryComponent.h"

#include "Core/BFMessageSubsystem.h"
#include "GameFramework/Actor.h"
#include "Inventory/BFItemUser.h"
#include "Logic/BFInventoryRules.h"
#include "SaveSystem/BFSaveGame.h"

#define LOCTEXT_NAMESPACE "BFInventory"

namespace
{
	const FName RecordKey(TEXT("Inventory"));
}

bool UBFInventoryComponent::AddToList(TArray<FBFInventorySlot>& List, const FBFItemData& Item, int32 Quantity, int32 SlotLimit)
{
	const int32 MaxStack = FMath::Max(1, Item.MaxStack);

	TArray<int32, TInlineAllocator<8>> ExistingStacks;
	for (const FBFInventorySlot& Slot : List)
	{
		if (Slot.Item.ItemId == Item.ItemId)
		{
			ExistingStacks.Add(Slot.Quantity);
		}
	}
	// SlotLimit < 0 = unlimited (key pouch); a large finite count keeps the arithmetic overflow-free.
	const int32 FreeSlots = SlotLimit < 0 ? 10000 : SlotLimit - List.Num();
	if (BFLogic::RoomForItem(MaxStack, ExistingStacks.GetData(), ExistingStacks.Num(), FreeSlots) < Quantity)
	{
		return false;
	}

	int32 Remaining = Quantity;
	for (FBFInventorySlot& Slot : List)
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
		FBFInventorySlot& Slot = List.AddDefaulted_GetRef();
		Slot.Item = Item;
		Slot.Quantity = FMath::Min(Remaining, MaxStack);
		Remaining -= Slot.Quantity;
	}
	return true;
}

bool UBFInventoryComponent::AddItem(const FBFItemData& Item, int32 Quantity)
{
	if (!Item.IsValid() || Quantity <= 0)
	{
		return false;
	}
	const bool bAdded = BFLogic::UsesCapacity(Item.IsKeyOrQuest())
		? AddToList(Slots, Item, Quantity, Capacity)
		: AddToList(KeyItems, Item, Quantity, -1);
	if (bAdded)
	{
		OnInventoryChanged.Broadcast();
	}
	return bAdded;
}

int32 UBFInventoryComponent::RemoveItem(FName ItemId, int32 Quantity)
{
	int32 Removed = 0;
	for (TArray<FBFInventorySlot>* List : {&Slots, &KeyItems})
	{
		for (int32 Index = List->Num() - 1; Index >= 0 && Removed < Quantity; --Index)
		{
			FBFInventorySlot& Slot = (*List)[Index];
			if (Slot.Item.ItemId != ItemId)
			{
				continue;
			}
			const int32 Taken = FMath::Min(Slot.Quantity, Quantity - Removed);
			Slot.Quantity -= Taken;
			Removed += Taken;
			if (Slot.Quantity <= 0)
			{
				List->RemoveAt(Index);
			}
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
	for (const TArray<FBFInventorySlot>* List : {&Slots, &KeyItems})
	{
		for (const FBFInventorySlot& Slot : *List)
		{
			if (Slot.Item.ItemId == ItemId)
			{
				Count += Slot.Quantity;
			}
		}
	}
	return Count;
}

const FBFItemData* UBFInventoryComponent::FindItem(FName ItemId) const
{
	for (const TArray<FBFInventorySlot>* List : {&Slots, &KeyItems})
	{
		for (const FBFInventorySlot& Slot : *List)
		{
			if (Slot.Item.ItemId == ItemId)
			{
				return &Slot.Item;
			}
		}
	}
	return nullptr;
}

IBFItemUser* UBFInventoryComponent::FindUserFor(const FBFItemData& Item) const
{
	const AActor* Owner = GetOwner();
	if (!Owner || Item.UseType == EBFItemUse::None)
	{
		return nullptr;
	}
	TInlineComponentArray<UActorComponent*> Components(Owner);
	for (UActorComponent* Component : Components)
	{
		IBFItemUser* User = Cast<IBFItemUser>(Component);
		if (User && User->HandlesItem(Item))
		{
			return User;
		}
	}
	return nullptr;
}

bool UBFInventoryComponent::CanUseItem(FName ItemId, FText& OutReason) const
{
	const FBFItemData* Item = FindItem(ItemId);
	if (!Item)
	{
		OutReason = LOCTEXT("NotCarried", "I don't have that.");
		return false;
	}
	const IBFItemUser* User = FindUserFor(*Item);
	if (!User)
	{
		OutReason = Item->UseType == EBFItemUse::None
			? LOCTEXT("Passive", "I'll use it when I find where it belongs.")
			: LOCTEXT("NoUse", "I can't use that right now.");
		return false;
	}
	return User->CanUseItem(*Item, OutReason);
}

bool UBFInventoryComponent::UseItem(FName ItemId)
{
	FText Reason;
	if (!CanUseItem(ItemId, Reason))
	{
		UBFMessageSubsystem::Post(this, Reason, 2.5f);
		return false;
	}

	// Copy: using the item may change the inventory (e.g. consume it) and invalidate pointers.
	const FBFItemData Item = *FindItem(ItemId);
	IBFItemUser* User = FindUserFor(Item);
	if (!User || !User->UseItem(Item))
	{
		return false;
	}
	if (Item.bConsumeOnUse)
	{
		RemoveItem(ItemId, 1);
	}
	else
	{
		OnInventoryChanged.Broadcast(); // state of the item's effect may have changed (on/off)
	}
	return true;
}

void UBFInventoryComponent::WriteSaveData(UBFSaveGame& Save) const
{
	FBFInventorySaveData Data;
	Data.Slots = Slots;
	Data.KeyItems = KeyItems;
	Save.WriteRecord(RecordKey, Data);
}

void UBFInventoryComponent::ReadSaveData(const UBFSaveGame& Save)
{
	FBFInventorySaveData Data;
	if (!Save.ReadRecord(RecordKey, Data))
	{
		return;
	}
	Slots = MoveTemp(Data.Slots);
	KeyItems = MoveTemp(Data.KeyItems);
	// A save from a build with a larger capacity is kept as-is: never delete the player's items.
	OnInventoryChanged.Broadcast();
}

#undef LOCTEXT_NAMESPACE
