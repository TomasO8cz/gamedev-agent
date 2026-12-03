// BLACK FREQUENCY - engine-independent inventory capacity and story-flag comparison rules.
// See BFMovementMath.h for why this has no Unreal includes.

#pragma once

namespace BFLogic
{
	/**
	 * How many more of one item type fit: free space in existing stacks of that item plus
	 * whole new stacks in free slots.
	 */
	inline int RoomForItem(int MaxStack, const int* ExistingStackQuantities, int NumExistingStacks, int FreeSlots)
	{
		const int Stack = MaxStack < 1 ? 1 : MaxStack;
		int Room = 0;
		for (int Index = 0; Index < NumExistingStacks; ++Index)
		{
			const int Space = Stack - ExistingStackQuantities[Index];
			Room += Space > 0 ? Space : 0;
		}
		Room += (FreeSlots > 0 ? FreeSlots : 0) * Stack;
		return Room;
	}

	/**
	 * Key and quest items live in a separate, unlimited pouch so a full inventory can never
	 * block story progress (no soft-locks).
	 */
	inline bool UsesCapacity(bool bIsKeyOrQuestItem)
	{
		return !bIsKeyOrQuestItem;
	}

	enum class ECompare : unsigned char
	{
		Equal,
		NotEqual,
		Greater,
		GreaterOrEqual,
		Less,
		LessOrEqual
	};

	/** Story flag condition: Value <Op> Target. Missing flags are read as 0 by callers. */
	inline bool Compare(int Value, ECompare Op, int Target)
	{
		switch (Op)
		{
		case ECompare::Equal:          return Value == Target;
		case ECompare::NotEqual:       return Value != Target;
		case ECompare::Greater:        return Value > Target;
		case ECompare::GreaterOrEqual: return Value >= Target;
		case ECompare::Less:           return Value < Target;
		case ECompare::LessOrEqual:    return Value <= Target;
		default:                       return false;
		}
	}
}
