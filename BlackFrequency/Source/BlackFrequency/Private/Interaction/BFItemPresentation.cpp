#include "Interaction/BFItemPresentation.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Inventory/BFItemTypes.h"

void BFItemPresentation::Apply(UStaticMeshComponent& Mesh, const FBFItemData& Item)
{
	// Synchronous load: fine for the prototype's handful of items (see KNOWN_LIMITATIONS.md).
	if (UStaticMesh* Authored = Item.InspectMesh.IsNull() ? nullptr : Item.InspectMesh.LoadSynchronous())
	{
		Mesh.SetStaticMesh(Authored);
		Mesh.SetRelativeScale3D(FVector::OneVector);
		return;
	}
	if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
	{
		Mesh.SetStaticMesh(Cube);
	}
	Mesh.SetRelativeScale3D(Item.PlaceholderScale);
}
