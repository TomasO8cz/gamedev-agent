#include "Interaction/BFLightSwitch.h"

#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "BFLightSwitch"

ABFLightSwitch::ABFLightSwitch()
{
	// Placeholder plate: 8 x 2 x 12 cm engine cube. Replace with SM_LightSwitch (ASSET_REQUIREMENTS.md).
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
		Mesh->SetRelativeScale3D(FVector(0.08f, 0.02f, 0.12f));
	}
}

void ABFLightSwitch::BeginPlay()
{
	Super::BeginPlay();
	ApplyToLights();
}

FText ABFLightSwitch::GetInteractionPrompt_Implementation(APawn* InteractingPawn) const
{
	return bLightsOn ? LOCTEXT("TurnOff", "Turn lights off") : LOCTEXT("TurnOn", "Turn lights on");
}

void ABFLightSwitch::HandleInteract(APawn* InteractingPawn)
{
	SetLightsOn(!bLightsOn);
}

void ABFLightSwitch::SetLightsOn(bool bOn)
{
	if (bLightsOn == bOn)
	{
		return;
	}
	bLightsOn = bOn;
	ApplyToLights();
	PlayOptionalSound(ToggleSound);
	OnToggled.Broadcast(this, bLightsOn);
}

void ABFLightSwitch::AddControlledLight(AActor* LightActor)
{
	if (LightActor)
	{
		ControlledLights.AddUnique(LightActor);
		ApplyToLights();
	}
}

void ABFLightSwitch::ApplyToLights()
{
	for (AActor* LightActor : ControlledLights)
	{
		if (!LightActor)
		{
			continue;
		}
		TInlineComponentArray<ULightComponent*> Lights(LightActor);
		for (ULightComponent* Light : Lights)
		{
			Light->SetVisibility(bLightsOn);
		}
	}
}

#undef LOCTEXT_NAMESPACE
