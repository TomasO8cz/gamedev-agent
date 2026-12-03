#include "Interaction/BFInteractionComponent.h"

#include "BlackFrequency.h"
#include "Core/BFCollisionChannels.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Interaction/BFInteractable.h"

UBFInteractionComponent::UBFInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UBFInteractionComponent::BeginPlay()
{
	Super::BeginPlay();
	TimeSinceTrace = TraceInterval; // trace on the first tick
}

void UBFInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetFocus(nullptr);
	Super::EndPlay(EndPlayReason);
}

void UBFInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Possession can happen after BeginPlay, so check every tick rather than disabling the tick.
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !Pawn->IsLocallyControlled())
	{
		return;
	}

	TimeSinceTrace += DeltaTime;
	if (TimeSinceTrace >= TraceInterval)
	{
		TimeSinceTrace = 0.0f;
		UpdateFocus();
	}
}

void UBFInteractionComponent::UpdateFocus()
{
	SetFocus(bInteractionEnabled ? TraceForInteractable() : nullptr);
}

AActor* UBFInteractionComponent::TraceForInteractable() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const AController* Controller = Pawn ? Pawn->GetController() : nullptr;
	UWorld* World = GetWorld();
	if (!Controller || !World)
	{
		return nullptr;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * InteractionDistance;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(BFInteractionTrace), /*bTraceComplex*/ false, Pawn);
	FHitResult Hit;
	const bool bHit = World->LineTraceSingleByChannel(Hit, ViewLocation, TraceEnd, BFCollision::Interaction, Params);

#if ENABLE_DRAW_DEBUG
	if (bDrawDebugTrace)
	{
		DrawDebugLine(World, ViewLocation, bHit ? Hit.ImpactPoint : TraceEnd, bHit ? FColor::Green : FColor::Red, false, TraceInterval);
	}
#endif

	// The first blocking hit decides: a wall in front of a door hides the door.
	AActor* HitActor = bHit ? Hit.GetActor() : nullptr;
	if (!HitActor || !HitActor->Implements<UBFInteractable>())
	{
		return nullptr;
	}
	return IBFInteractable::Execute_CanInteract(HitActor, const_cast<APawn*>(Pawn)) ? HitActor : nullptr;
}

void UBFInteractionComponent::SetFocus(AActor* NewFocus)
{
	AActor* OldFocus = FocusedActor.Get();
	if (OldFocus == NewFocus)
	{
		return;
	}

	if (OldFocus && OldFocus->Implements<UBFInteractable>())
	{
		IBFInteractable::Execute_SetInteractionFocus(OldFocus, false);
	}
	FocusedActor = NewFocus;
	if (NewFocus)
	{
		IBFInteractable::Execute_SetInteractionFocus(NewFocus, true);
	}
	OnFocusChanged.Broadcast(NewFocus);
}

bool UBFInteractionComponent::TryInteract()
{
	if (!bInteractionEnabled)
	{
		return false;
	}

	UpdateFocus();
	AActor* Target = FocusedActor.Get();
	if (!Target)
	{
		return false;
	}

	APawn* Pawn = Cast<APawn>(GetOwner());
	UE_LOG(LogBFInteraction, Verbose, TEXT("%s interacts with %s"), *GetNameSafe(Pawn), *GetNameSafe(Target));
	IBFInteractable::Execute_Interact(Target, Pawn);
	return true;
}

void UBFInteractionComponent::SetInteractionEnabled(bool bEnabled)
{
	bInteractionEnabled = bEnabled;
	if (!bEnabled)
	{
		SetFocus(nullptr);
	}
}

FText UBFInteractionComponent::GetFocusPrompt() const
{
	AActor* Target = FocusedActor.Get();
	if (!Target || !Target->Implements<UBFInteractable>())
	{
		return FText::GetEmpty();
	}
	return IBFInteractable::Execute_GetInteractionPrompt(Target, Cast<APawn>(GetOwner()));
}
