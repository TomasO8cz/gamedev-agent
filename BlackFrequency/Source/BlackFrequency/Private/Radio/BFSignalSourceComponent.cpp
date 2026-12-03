#include "Radio/BFSignalSourceComponent.h"

#include "Radio/BFRadioSignalSubsystem.h"

void UBFSignalSourceComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UBFRadioSignalSubsystem* Signals = UBFRadioSignalSubsystem::Get(this))
	{
		Signals->RegisterSource(this);
	}
}

void UBFSignalSourceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBFRadioSignalSubsystem* Signals = UBFRadioSignalSubsystem::Get(this))
	{
		Signals->UnregisterSource(this);
	}
	Super::EndPlay(EndPlayReason);
}
