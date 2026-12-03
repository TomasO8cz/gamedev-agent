#pragma once

#include "CoreMinimal.h"
#include "BFItemTypes.generated.h"

class UStaticMesh;

UENUM(BlueprintType)
enum class EBFItemCategory : uint8
{
	Generic,
	/** Doors, lockers. Stored in the key pouch: never uses capacity, never dropped. */
	KeyItem,
	Battery,
	Medical,
	Tool,
	/** Story items. Stored in the key pouch like key items. */
	Quest
};

/** What "Use" does. Resolved by IBFItemUser components on the owner, never by the inventory. */
UENUM(BlueprintType)
enum class EBFItemUse : uint8
{
	/** Not directly usable (keys and tools are checked automatically by the world). */
	None,
	/** Replace the flashlight battery; UseAmount = new charge (0..1). */
	Battery,
	/** Restore health; UseAmount = health restored. */
	Medical,
	ToggleFlashlight,
	ToggleRadio,
	/** Play LinkedSignalId on a radio with a tape deck. */
	PlayRecording
};

/**
 * Static description of an item. Placed pickups carry their definition inline; Prompt 5 moves
 * definitions to a DT_Items data table keyed by ItemId (see KNOWN_LIMITATIONS.md).
 */
USTRUCT(BlueprintType)
struct BLACKFREQUENCY_API FBFItemData
{
	GENERATED_BODY()

	/** Stable ID used by saves, doors (RequiredKeyItemId), receivers and story conditions. */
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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item|Use")
	EBFItemUse UseType = EBFItemUse::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item|Use")
	float UseAmount = 0.0f;

	/** Remove one from the stack after a successful use. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item|Use")
	bool bConsumeOnUse = false;

	/** Cassettes: the radio signal (recording) this tape contains. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item|Use")
	FName LinkedSignalId;

	/** Mesh shown when inspecting from the inventory. Unset = placeholder cube. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item|Presentation")
	TSoftObjectPtr<UStaticMesh> InspectMesh;

	/** Scale of the placeholder cube (engine cube = 100 cm) when InspectMesh is unset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item|Presentation")
	FVector PlaceholderScale = FVector(0.1f);

	bool IsValid() const { return !ItemId.IsNone(); }
	bool IsKeyOrQuest() const { return Category == EBFItemCategory::KeyItem || Category == EBFItemCategory::Quest; }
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

USTRUCT()
struct BLACKFREQUENCY_API FBFInventorySaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FBFInventorySlot> Slots;

	UPROPERTY()
	TArray<FBFInventorySlot> KeyItems;
};
