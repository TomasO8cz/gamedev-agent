#include "Interaction/BFItemInspectProxy.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Interaction/BFItemPresentation.h"

ABFItemInspectProxy::ABFItemInspectProxy()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->CastShadow = false;
	RootComponent = Mesh;
}

ABFItemInspectProxy* ABFItemInspectProxy::Spawn(UWorld* World, const FBFItemData& Item, const FTransform& Transform)
{
	if (!World)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags |= RF_Transient;
	ABFItemInspectProxy* Proxy = World->SpawnActor<ABFItemInspectProxy>(StaticClass(), Transform, Params);
	if (Proxy)
	{
		Proxy->SetItem(Item);
	}
	return Proxy;
}

void ABFItemInspectProxy::SetItem(const FBFItemData& NewItem)
{
	Item = NewItem;
	BFItemPresentation::Apply(*Mesh, Item);
}

void ABFItemInspectProxy::OnInspectionFinished_Implementation(APawn* InspectingPawn, bool bTaken)
{
	Destroy();
}
