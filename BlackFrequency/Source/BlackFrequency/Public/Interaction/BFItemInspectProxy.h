#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/BFInspectable.h"
#include "Inventory/BFItemTypes.h"
#include "BFItemInspectProxy.generated.h"

class UStaticMeshComponent;

/**
 * Temporary stand-in used to inspect an item that is already in the inventory: spawned in
 * front of the camera, handed to UBFInspectionComponent, destroyed when inspection ends.
 */
UCLASS(NotBlueprintable)
class BLACKFREQUENCY_API ABFItemInspectProxy : public AActor, public IBFInspectable
{
	GENERATED_BODY()

public:
	ABFItemInspectProxy();

	/** Spawns a proxy for Item at Transform. */
	static ABFItemInspectProxy* Spawn(UWorld* World, const FBFItemData& Item, const FTransform& Transform);

	virtual FText GetInspectionTitle_Implementation() const override { return Item.DisplayName; }
	virtual FText GetInspectionDescription_Implementation() const override { return Item.Description; }
	virtual bool CanBeTaken_Implementation() const override { return false; }
	virtual void OnInspectionFinished_Implementation(APawn* InspectingPawn, bool bTaken) override;

private:
	void SetItem(const FBFItemData& NewItem);

	UPROPERTY(VisibleAnywhere, Category = "BlackFrequency|Inspection")
	TObjectPtr<UStaticMeshComponent> Mesh;

	FBFItemData Item;
};
