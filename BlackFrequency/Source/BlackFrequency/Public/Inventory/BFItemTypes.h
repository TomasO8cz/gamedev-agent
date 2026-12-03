#pragma once

#include "CoreMinimal.h"
#include "BFItemTypes.generated.h"

UENUM(BlueprintType)
enum class EBFItemCategory : uint8
{
	Generic,
	KeyItem,
	Battery,
	Medical,
	Tool,
	Quest
};

/**
 * Static description of an item. Prompt 1 stores it inline on pickups; Prompt 2 moves item
 * definitions into a DataTable/Primary Data Assets keyed by ItemId.
 */
USTRUCT(BlueprintType)
struct BLACKFREQUENCY_API FBFItemData
{
	GENERATED_BODY()

	/** Stable ID used by saves, doors (RequiredKeyItemId) and story conditions. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	EBFItemCategory Category = EBFItemCategory::Generic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (ClampMin = "1"))
	int32 MaxStack = 1;

	bool IsValid() const { return !ItemId.IsNone(); }
};

USTRUCT(BlueprintType)
struct BLACKFREQUENCY_API FBFInventorySlot
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	FBFItemData Item;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	int32 Quantity = 0;
};
