#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "BFRadioInterferenceComponent.generated.h"

/**
 * Disturbs radio reception nearby: generators, electrical faults and - from Prompt 3 -
 * THE LISTENER, which makes the radio an early-warning device.
 */
UCLASS(ClassGroup = (BlackFrequency), meta = (BlueprintSpawnableComponent))
class BLACKFREQUENCY_API UBFRadioInterferenceComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	/** Interference at the centre, 0..1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Radio", meta = (ClampMin = "0", ClampMax = "1"))
	float Strength = 0.6f;

	/** Falls to zero at this distance (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Radio", meta = (ClampMin = "1"))
	float Radius = 400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Radio")
	bool bActive = true;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
