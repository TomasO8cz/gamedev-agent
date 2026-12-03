#include "Interaction/BFInspectionComponent.h"

#include "BlackFrequency.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Interaction/BFInspectable.h"

UBFInspectionComponent::UBFInspectionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	// After the camera has moved this frame, so the held object does not lag a frame behind.
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

bool UBFInspectionComponent::GetViewPoint(FVector& OutLocation, FRotator& OutRotation) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const AController* Controller = Pawn ? Pawn->GetController() : nullptr;
	if (!Controller)
	{
		return false;
	}
	Controller->GetPlayerViewPoint(OutLocation, OutRotation);
	return true;
}

bool UBFInspectionComponent::BeginInspection(AActor* Target)
{
	if (IsInspecting() || !Target || !Target->Implements<UBFInspectable>())
	{
		return false;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	if (!GetViewPoint(ViewLocation, ViewRotation))
	{
		return false;
	}

	InspectedActor = Target;
	OriginalTransform = Target->GetActorTransform();
	bOriginalCollisionEnabled = Target->GetActorEnableCollision();
	Target->SetActorEnableCollision(false);

	// Start from the object's current orientation relative to the camera, so it doesn't snap.
	HeldRotation = ViewRotation.Quaternion().Inverse() * Target->GetActorQuat();
	CurrentLocation = Target->GetActorLocation();

	SetComponentTickEnabled(true);
	OnInspectionStateChanged.Broadcast(true);
	UE_LOG(LogBFInteraction, Verbose, TEXT("Inspecting %s"), *GetNameSafe(Target));
	return true;
}

void UBFInspectionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* Target = InspectedActor.Get();
	FVector ViewLocation;
	FRotator ViewRotation;
	if (!Target)
	{
		// Destroyed while held (e.g. by a scripted event): leave inspection cleanly.
		EndInspection(false);
		return;
	}
	if (!GetViewPoint(ViewLocation, ViewRotation))
	{
		return;
	}

	const FVector HoldPoint = ViewLocation + ViewRotation.Vector() * HoldDistance;
	CurrentLocation = FMath::VInterpTo(CurrentLocation, HoldPoint, DeltaTime, MoveInterpSpeed);
	Target->SetActorLocationAndRotation(CurrentLocation, ViewRotation.Quaternion() * HeldRotation);
}

void UBFInspectionComponent::AddInspectRotation(const FVector2D& Input)
{
	if (!IsInspecting())
	{
		return;
	}
	// Rotate around the camera's up axis (yaw) and right axis (pitch), in camera space.
	const FQuat Yaw(FVector::UpVector, FMath::DegreesToRadians(-Input.X * RotationRate));
	const FQuat Pitch(FVector::RightVector, FMath::DegreesToRadians(Input.Y * RotationRate));
	HeldRotation = (Yaw * Pitch * HeldRotation).GetNormalized();
}

bool UBFInspectionComponent::CanTakeInspected() const
{
	const AActor* Target = InspectedActor.Get();
	return Target && IBFInspectable::Execute_CanBeTaken(Target);
}

void UBFInspectionComponent::ConfirmInspection()
{
	EndInspection(CanTakeInspected());
}

void UBFInspectionComponent::CancelInspection()
{
	EndInspection(false);
}

void UBFInspectionComponent::EndInspection(bool bTaken)
{
	AActor* Target = InspectedActor.Get();
	const bool bWasInspecting = InspectedActor.IsValid() || IsComponentTickEnabled();
	InspectedActor.Reset();
	SetComponentTickEnabled(false);

	if (Target)
	{
		// Always restore first so a "take" that fails (full inventory) leaves the world intact.
		Target->SetActorTransform(OriginalTransform);
		Target->SetActorEnableCollision(bOriginalCollisionEnabled);
		IBFInspectable::Execute_OnInspectionFinished(Target, Cast<APawn>(GetOwner()), bTaken);
	}

	if (bWasInspecting)
	{
		OnInspectionStateChanged.Broadcast(false);
	}
}

void UBFInspectionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsInspecting())
	{
		EndInspection(false);
	}
	Super::EndPlay(EndPlayReason);
}
