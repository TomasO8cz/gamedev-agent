#include "Interaction/BFPickup.h"

#include "BlackFrequency.h"
#include "Components/StaticMeshComponent.h"
#include "Core/BFMessageSubsystem.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Interaction/BFInspectionComponent.h"
#include "Interaction/BFItemPresentation.h"
#include "Inventory/BFInventoryComponent.h"
#include "SaveSystem/BFWorldStateSubsystem.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "BFPickup"

ABFPickup::ABFPickup()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
		Mesh->SetRelativeScale3D(FVector(0.10f, 0.065f, 0.015f)); // roughly cassette-sized placeholder
	}
	Mesh->SetMobility(EComponentMobility::Movable);
}

void ABFPickup::SetItem(const FBFItemData& NewItem, int32 NewQuantity, FName NewSaveId)
{
	Item = NewItem;
	Quantity = FMath::Max(1, NewQuantity);
	PickupSaveId = NewSaveId;
	if (bUseItemPresentation)
	{
		BFItemPresentation::Apply(*Mesh, Item);
	}
	// Spawned after BeginPlay (the test station): check the saved state now.
	if (HasActorBegunPlay())
	{
		HandleWorldStateRestored();
	}
}

void ABFPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (bUseItemPresentation && Item.IsValid())
	{
		BFItemPresentation::Apply(*Mesh, Item);
	}
}

void ABFPickup::BeginPlay()
{
	Super::BeginPlay();
	if (UBFWorldStateSubsystem* WorldState = UBFWorldStateSubsystem::Get(this))
	{
		WorldStateHandle = WorldState->OnRestored.AddUObject(this, &ABFPickup::HandleWorldStateRestored);
	}
	HandleWorldStateRestored();
}

void ABFPickup::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBFWorldStateSubsystem* WorldState = UBFWorldStateSubsystem::Get(this))
	{
		WorldState->OnRestored.Remove(WorldStateHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void ABFPickup::HandleWorldStateRestored()
{
	const UBFWorldStateSubsystem* WorldState = UBFWorldStateSubsystem::Get(this);
	SetTakenState(WorldState && WorldState->IsConsumed(PickupSaveId));
}

void ABFPickup::SetTakenState(bool bTaken)
{
	SetActorHiddenInGame(bTaken);
	SetActorEnableCollision(!bTaken);
	SetInteractionEnabled(!bTaken);
}

FText ABFPickup::GetInteractionPrompt_Implementation(APawn* InteractingPawn) const
{
	return bInspectBeforeTaking
		? FText::Format(LOCTEXT("Examine", "Examine {0}"), Item.DisplayName)
		: FText::Format(LOCTEXT("Take", "Take {0}"), Item.DisplayName);
}

void ABFPickup::HandleInteract(APawn* InteractingPawn)
{
	UBFInspectionComponent* Inspection = InteractingPawn ? InteractingPawn->FindComponentByClass<UBFInspectionComponent>() : nullptr;
	if (bInspectBeforeTaking && Inspection && Inspection->BeginInspection(this))
	{
		return; // OnInspectionFinished decides
	}
	TryTake(InteractingPawn);
}

void ABFPickup::OnInspectionFinished_Implementation(APawn* InspectingPawn, bool bTaken)
{
	if (bTaken)
	{
		TryTake(InspectingPawn);
	}
}

bool ABFPickup::TryTake(APawn* InteractingPawn)
{
	UBFInventoryComponent* Inventory = InteractingPawn ? InteractingPawn->FindComponentByClass<UBFInventoryComponent>() : nullptr;
	if (!Inventory)
	{
		UE_LOG(LogBFInteraction, Warning, TEXT("%s has no inventory; cannot take %s"), *GetNameSafe(InteractingPawn), *Item.ItemId.ToString());
		return false;
	}
	if (!Inventory->AddItem(Item, Quantity))
	{
		UBFMessageSubsystem::Post(this, LOCTEXT("Full", "I can't carry any more."), 2.5f);
		return false;
	}

	PlayOptionalSound(PickupSound);
	UBFMessageSubsystem::Post(this, FText::Format(LOCTEXT("Taken", "Picked up: {0}"), Item.DisplayName), 2.5f);
	UBFWorldStateSubsystem* WorldState = UBFWorldStateSubsystem::Get(this);
	if (WorldState && !PickupSaveId.IsNone())
	{
		// Kept (hidden) rather than destroyed so an in-place load can bring it back.
		WorldState->MarkConsumed(PickupSaveId);
		SetTakenState(true);
	}
	else
	{
		Destroy();
	}
	return true;
}

#undef LOCTEXT_NAMESPACE
