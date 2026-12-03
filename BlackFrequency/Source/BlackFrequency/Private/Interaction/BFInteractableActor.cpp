#include "Interaction/BFInteractableActor.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

ABFInteractableActor::ABFInteractableActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	InteractionPrompt = NSLOCTEXT("BlackFrequency", "DefaultInteractPrompt", "Use");
}

bool ABFInteractableActor::CanInteract_Implementation(APawn* InteractingPawn) const
{
	return bInteractionEnabled;
}

void ABFInteractableActor::Interact_Implementation(APawn* InteractingPawn)
{
	if (!bInteractionEnabled)
	{
		return;
	}
	HandleInteract(InteractingPawn);
	OnInteracted.Broadcast(InteractingPawn);
}

FText ABFInteractableActor::GetInteractionPrompt_Implementation(APawn* InteractingPawn) const
{
	return InteractionPrompt;
}

void ABFInteractableActor::SetInteractionFocus_Implementation(bool bFocused)
{
	if (FocusStencilValue <= 0)
	{
		return;
	}
	TInlineComponentArray<UPrimitiveComponent*> Primitives(this);
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		Primitive->SetRenderCustomDepth(bFocused);
		Primitive->SetCustomDepthStencilValue(bFocused ? FocusStencilValue : 0);
	}
}

void ABFInteractableActor::PlayOptionalSound(USoundBase* Sound) const
{
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation());
	}
}
