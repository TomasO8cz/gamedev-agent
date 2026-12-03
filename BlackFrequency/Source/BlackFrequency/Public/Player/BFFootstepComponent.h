#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Player/BFMovementTypes.h"
#include "BFFootstepComponent.generated.h"

class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBFOnFootstep, EBFMovementGait, Gait, float, Loudness);

/**
 * Plays walking/running/crouching footstep sounds on each foot plant and reports the step as
 * an AI noise event (MakeNoise), so the Listener can hear sprinting but barely hears crouching.
 * Sounds are optional; without them only the noise event and delegate fire.
 */
UCLASS(ClassGroup = (BlackFrequency), meta = (BlueprintSpawnableComponent))
class BLACKFREQUENCY_API UBFFootstepComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Footsteps")
	void HandleFootPlant(EBFMovementGait Gait);

	UPROPERTY(BlueprintAssignable, Category = "BlackFrequency|Footsteps")
	FBFOnFootstep OnFootstep;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Footsteps")
	TObjectPtr<USoundBase> WalkSound;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Footsteps")
	TObjectPtr<USoundBase> RunSound;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Footsteps")
	TObjectPtr<USoundBase> CrouchSound;

	/** Hearing range in cm for a loudness-1 step (sprint). Quieter gaits scale it down. */
	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Footsteps", meta = (ClampMin = "0"))
	float NoiseRange = 1500.0f;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Footsteps")
	FName NoiseTag = TEXT("Footstep");
};
