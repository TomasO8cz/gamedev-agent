#include "Interaction/BFDoor.h"

#include "BlackFrequency.h"
#include "Components/StaticMeshComponent.h"
#include "Core/BFMessageSubsystem.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Inventory/BFInventoryComponent.h"
#include "Logic/BFDoorMath.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "BFDoor"

ABFDoor::ABFDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // only ticks while swinging

	// Root = hinge; the base class mesh becomes the leaf, offset so it rotates about its edge.
	Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
	RootComponent = Hinge;
	LeafPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeafPivot"));
	LeafPivot->SetupAttachment(Hinge);
	Mesh->SetupAttachment(LeafPivot);

	// Placeholder leaf: engine cube scaled to 98 x 8 x 210 cm. Replace with SM_Door_* (see ASSET_REQUIREMENTS.md).
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
		Mesh->SetRelativeLocation(FVector(49.0f, 0.0f, 105.0f));
		Mesh->SetRelativeScale3D(FVector(0.98f, 0.08f, 2.1f));
	}
	Hinge->SetMobility(EComponentMobility::Movable);
	LeafPivot->SetMobility(EComponentMobility::Movable);
	Mesh->SetMobility(EComponentMobility::Movable);
}

void ABFDoor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyAngle();
}

FText ABFDoor::GetInteractionPrompt_Implementation(APawn* InteractingPawn) const
{
	if (bLocked)
	{
		const UBFInventoryComponent* Inventory = InteractingPawn ? InteractingPawn->FindComponentByClass<UBFInventoryComponent>() : nullptr;
		const bool bHasKey = !RequiredKeyItemId.IsNone() && Inventory && Inventory->HasItem(RequiredKeyItemId);
		return bHasKey ? LOCTEXT("Unlock", "Unlock") : LOCTEXT("Locked", "Locked");
	}
	return IsOpenOrOpening() ? LOCTEXT("Close", "Close") : LOCTEXT("Open", "Open");
}

void ABFDoor::HandleInteract(APawn* InteractingPawn)
{
	if (bLocked)
	{
		const UBFInventoryComponent* Inventory = InteractingPawn ? InteractingPawn->FindComponentByClass<UBFInventoryComponent>() : nullptr;
		if (!RequiredKeyItemId.IsNone() && Inventory && Inventory->HasItem(RequiredKeyItemId))
		{
			SetLocked(false);
			PlayOptionalSound(UnlockSound);
			OpenDoor(InteractingPawn);
		}
		else
		{
			PlayOptionalSound(LockedSound);
			UBFMessageSubsystem::Post(this, LOCTEXT("LockedMessage", "It's locked."), 2.0f);
			OnLockedAttempt.Broadcast(this);
		}
		return;
	}

	if (IsOpenOrOpening())
	{
		CloseDoor();
	}
	else
	{
		OpenDoor(InteractingPawn);
	}
}

void ABFDoor::OpenDoor(AActor* Opener)
{
	if (bLocked)
	{
		return;
	}

	float Sign = -1.0f;
	if (Opener)
	{
		const FVector ToOpener = (Opener->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		Sign = BFLogic::ChooseSwingSign(static_cast<float>(FVector::DotProduct(GetActorRightVector(), ToOpener)));
	}
	// If the door is already swinging one way, keep that side instead of snapping through the frame.
	if (!BFLogic::IsDoorClosed(CurrentAngle))
	{
		Sign = CurrentAngle > 0.0f ? 1.0f : -1.0f;
	}

	TargetAngle = Sign * OpenAngle;
	SetActorTickEnabled(true);
	PlayOptionalSound(OpenSound);
	OnDoorStateChanged.Broadcast(this, true);
}

void ABFDoor::CloseDoor()
{
	TargetAngle = 0.0f;
	SetActorTickEnabled(true);
	PlayOptionalSound(CloseSound);
	OnDoorStateChanged.Broadcast(this, false);
}

void ABFDoor::SetLocked(bool bNewLocked)
{
	bLocked = bNewLocked;
}

void ABFDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	CurrentAngle = BFLogic::StepTowards(CurrentAngle, TargetAngle, SwingSpeed * DeltaSeconds);
	ApplyAngle();
	if (CurrentAngle == TargetAngle)
	{
		SetActorTickEnabled(false);
	}
}

void ABFDoor::ApplyAngle()
{
	if (LeafPivot)
	{
		LeafPivot->SetRelativeRotation(FRotator(0.0f, CurrentAngle, 0.0f));
	}
}

#undef LOCTEXT_NAMESPACE
