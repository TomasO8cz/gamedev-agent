#include "Radio/BFRadio.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Radio/BFRadioOperatorComponent.h"
#include "Radio/BFRadioReceiverComponent.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "BFRadio"

ABFRadio::ABFRadio()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
		Mesh->SetRelativeScale3D(FVector(0.35f, 0.6f, 0.3f)); // placeholder receiver cabinet
	}

	Receiver = CreateDefaultSubobject<UBFRadioReceiverComponent>(TEXT("Receiver"));
	Receiver->SetupAttachment(Mesh);
	Receiver->Sensitivity = 1.3f;
	Receiver->Directivity = 0.0f;
	Receiver->bHasTapeDeck = true;
	Receiver->StartFrequency = 88.0f;

	InteractionPrompt = LOCTEXT("Use", "Use radio");
}

bool ABFRadio::CanInteract_Implementation(APawn* InteractingPawn) const
{
	const UBFRadioOperatorComponent* Operator = InteractingPawn ? InteractingPawn->FindComponentByClass<UBFRadioOperatorComponent>() : nullptr;
	return Super::CanInteract_Implementation(InteractingPawn) && Operator && !Operator->IsOperating();
}

FText ABFRadio::GetInteractionPrompt_Implementation(APawn* InteractingPawn) const
{
	return InteractionPrompt;
}

void ABFRadio::HandleInteract(APawn* InteractingPawn)
{
	if (UBFRadioOperatorComponent* Operator = InteractingPawn ? InteractingPawn->FindComponentByClass<UBFRadioOperatorComponent>() : nullptr)
	{
		Operator->BeginOperating(this);
	}
}

#undef LOCTEXT_NAMESPACE
