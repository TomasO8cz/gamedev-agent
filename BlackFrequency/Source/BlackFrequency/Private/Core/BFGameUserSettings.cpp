#include "Core/BFGameUserSettings.h"

#include "Engine/Engine.h"
#include "Logic/BFSettingsMath.h"

UBFGameUserSettings::UBFGameUserSettings(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// The base constructor cannot dispatch to our SetToDefaults override, so set ours here.
	ResetGameplayDefaults();
}

UBFGameUserSettings* UBFGameUserSettings::Get()
{
	return GEngine ? Cast<UBFGameUserSettings>(GEngine->GetGameUserSettings()) : nullptr;
}

void UBFGameUserSettings::SetToDefaults()
{
	Super::SetToDefaults();
	ResetGameplayDefaults();
	Changed();
}

void UBFGameUserSettings::ResetGameplayDefaults()
{
	MouseSensitivity = BFLogic::Settings::MouseSensitivity.Default;
	GamepadSensitivity = BFLogic::Settings::GamepadSensitivity.Default;
	bInvertLookY = false;
	HeadBobIntensity = BFLogic::Settings::HeadBobIntensity.Default;
	FieldOfView = BFLogic::Settings::FieldOfView.Default;
	bToggleCrouch = false;
}

void UBFGameUserSettings::Changed()
{
	OnSettingsChanged.Broadcast();
}

void UBFGameUserSettings::SetMouseSensitivity(float Value)
{
	MouseSensitivity = BFLogic::Settings::MouseSensitivity.Clamp(Value);
	Changed();
}

void UBFGameUserSettings::SetGamepadSensitivity(float Value)
{
	GamepadSensitivity = BFLogic::Settings::GamepadSensitivity.Clamp(Value);
	Changed();
}

void UBFGameUserSettings::SetInvertLookY(bool bValue)
{
	bInvertLookY = bValue;
	Changed();
}

void UBFGameUserSettings::SetHeadBobIntensity(float Value)
{
	HeadBobIntensity = BFLogic::Settings::HeadBobIntensity.Clamp(Value);
	Changed();
}

void UBFGameUserSettings::SetFieldOfView(float Value)
{
	FieldOfView = BFLogic::Settings::FieldOfView.Clamp(Value);
	Changed();
}

void UBFGameUserSettings::SetToggleCrouch(bool bValue)
{
	bToggleCrouch = bValue;
	Changed();
}
