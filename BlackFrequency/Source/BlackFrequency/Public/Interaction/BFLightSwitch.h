#pragma once

#include "CoreMinimal.h"
#include "Interaction/BFInteractableActor.h"
#include "BFLightSwitch.generated.h"

class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBFOnLightSwitchToggled, ABFLightSwitch*, Switch, bool, bOn);

/**
 * Wall switch that toggles every light component on the actors in ControlledLights.
 * Lights are hidden/shown rather than destroyed, so their placement and settings survive.
 */
UCLASS(Blueprintable)
class BLACKFREQUENCY_API ABFLightSwitch : public ABFInteractableActor
{
	GENERATED_BODY()

public:
	ABFLightSwitch();

	virtual FText GetInteractionPrompt_Implementation(APawn* InteractingPawn) const override;

	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|LightSwitch")
	void SetLightsOn(bool bOn);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|LightSwitch")
	bool AreLightsOn() const { return bLightsOn; }

	/** For actors spawned at runtime (the test station). Applies the current on/off state. */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|LightSwitch")
	void AddControlledLight(AActor* LightActor);

	UPROPERTY(BlueprintAssignable, Category = "BlackFrequency|LightSwitch")
	FBFOnLightSwitchToggled OnToggled;

protected:
	virtual void BeginPlay() override;
	virtual void HandleInteract(APawn* InteractingPawn) override;

	void ApplyToLights();

	/** Actors whose light components this switch controls (point, spot, rect lights...). */
	UPROPERTY(EditInstanceOnly, Category = "BlackFrequency|LightSwitch")
	TArray<TObjectPtr<AActor>> ControlledLights;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|LightSwitch")
	bool bLightsOn = true;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|LightSwitch|Audio")
	TObjectPtr<USoundBase> ToggleSound;
};
