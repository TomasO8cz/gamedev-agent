#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "BFGameUserSettings.generated.h"

/**
 * Per-user options saved to GameUserSettings.ini. Ranges and defaults come from
 * BFLogic::Settings (Logic/BFSettingsMath.h) so UI, gameplay and tests share one definition.
 * Video options (resolution, VSync, quality) are inherited from UGameUserSettings.
 */
UCLASS(Config = GameUserSettings, ConfigDoNotCheckDefaults)
class BLACKFREQUENCY_API UBFGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	UBFGameUserSettings(const FObjectInitializer& ObjectInitializer);

	/** The active settings object, or nullptr very early in startup. */
	static UBFGameUserSettings* Get();

	virtual void SetToDefaults() override;

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Settings")
	float GetMouseSensitivity() const { return MouseSensitivity; }
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Settings")
	void SetMouseSensitivity(float Value);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Settings")
	float GetGamepadSensitivity() const { return GamepadSensitivity; }
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Settings")
	void SetGamepadSensitivity(float Value);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Settings")
	bool GetInvertLookY() const { return bInvertLookY; }
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Settings")
	void SetInvertLookY(bool bValue);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Settings")
	float GetHeadBobIntensity() const { return HeadBobIntensity; }
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Settings")
	void SetHeadBobIntensity(float Value);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Settings")
	float GetFieldOfView() const { return FieldOfView; }
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Settings")
	void SetFieldOfView(float Value);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Settings")
	bool GetToggleCrouch() const { return bToggleCrouch; }
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Settings")
	void SetToggleCrouch(bool bValue);

	/** Fired after any BLACK FREQUENCY setting changes, so live systems re-read it. */
	DECLARE_MULTICAST_DELEGATE(FOnBFSettingsChanged);
	FOnBFSettingsChanged OnSettingsChanged;

private:
	void ResetGameplayDefaults();
	void Changed();

	UPROPERTY(Config)
	float MouseSensitivity;

	UPROPERTY(Config)
	float GamepadSensitivity;

	UPROPERTY(Config)
	bool bInvertLookY;

	UPROPERTY(Config)
	float HeadBobIntensity;

	UPROPERTY(Config)
	float FieldOfView;

	UPROPERTY(Config)
	bool bToggleCrouch;
};
