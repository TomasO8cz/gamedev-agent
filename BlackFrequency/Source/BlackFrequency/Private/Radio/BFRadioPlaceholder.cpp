#include "Radio/BFRadioPlaceholder.h"

#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/BFMessageSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "BFRadioPlaceholder"

ABFRadioPlaceholder::ABFRadioPlaceholder()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
		Mesh->SetRelativeScale3D(FVector(0.25f, 0.45f, 0.25f));
	}

	StaticAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("StaticAudio"));
	StaticAudio->SetupAttachment(Mesh);
	StaticAudio->bAutoActivate = false;
}

FText ABFRadioPlaceholder::GetInteractionPrompt_Implementation(APawn* InteractingPawn) const
{
	return bPowered ? LOCTEXT("TurnOff", "Turn radio off") : LOCTEXT("TurnOn", "Turn radio on");
}

void ABFRadioPlaceholder::HandleInteract(APawn* InteractingPawn)
{
	SetPowered(!bPowered);
}

void ABFRadioPlaceholder::SetPowered(bool bOn)
{
	if (bPowered == bOn)
	{
		return;
	}
	bPowered = bOn;

	if (bPowered && StaticLoop)
	{
		StaticAudio->SetSound(StaticLoop);
		StaticAudio->Play();
	}
	else
	{
		StaticAudio->Stop();
	}

	if (bPowered)
	{
		UBFMessageSubsystem::Post(this, LOCTEXT("Static", "Only static. (Radio placeholder: tuning arrives with the radio system.)"), 3.5f);
	}
	OnPowerChanged.Broadcast(bPowered);
}

#undef LOCTEXT_NAMESPACE
