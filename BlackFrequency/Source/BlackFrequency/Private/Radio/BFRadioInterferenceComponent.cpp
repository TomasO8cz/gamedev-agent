#include "Radio/BFRadioInterferenceComponent.h"

#include "Radio/BFRadioSignalSubsystem.h"

void UBFRadioInterferenceComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UBFRadioSignalSubsystem* Signals = UBFRadioSignalSubsystem::Get(this))
	{
		Signals->RegisterInterference(this);
	}
}

void UBFRadioInterferenceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBFRadioSignalSubsystem* Signals = UBFRadioSignalSubsystem::Get(this))
	{
		Signals->UnregisterInterference(this);
	}
	Super::EndPlay(EndPlayReason);
}
