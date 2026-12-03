#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Logic/BFMovementMath.h"
#include "Player/BFMovementTypes.h"
#include "BFHeadBobComponent.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FBFOnFootPlant, EBFMovementGait /*Gait*/);

/**
 * Tracks the walk cycle of the owning character from its real ground movement and produces:
 *  - a small camera offset (vertical + lateral), scaled by the user's head bob intensity, and
 *  - a foot-plant event twice per cycle, used for footstep audio and AI noise.
 * The cycle keeps running at intensity 0, so footsteps never depend on the visual setting.
 * Rules: Logic/BFMovementMath.h.
 */
UCLASS(ClassGroup = (BlackFrequency), meta = (BlueprintSpawnableComponent))
class BLACKFREQUENCY_API UBFHeadBobComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBFHeadBobComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Current smoothed offset in camera space: X = lateral (right), Y = vertical (up), in cm. */
	FVector2D GetCurrentOffset() const { return CurrentOffset; }

	/** 0 = off, 1 = full. Normally driven by UBFGameUserSettings. */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|HeadBob")
	void SetIntensity(float NewIntensity);

	/** Character sets this each frame from its gait selection. */
	void SetGait(EBFMovementGait NewGait) { Gait = NewGait; }

	/** Ground speed that counts as "1.0" for bob amplitude (the character's walk speed). */
	void SetReferenceSpeed(float Speed) { ReferenceSpeed = FMath::Max(1.0f, Speed); }

	FBFOnFootPlant OnFootPlant;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|HeadBob")
	float VerticalAmplitude = 1.4f;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|HeadBob")
	float LateralAmplitude = 0.8f;

	/** How fast the offset follows the target; also how fast it settles when stopping. */
	UPROPERTY(EditAnywhere, Category = "BlackFrequency|HeadBob", meta = (ClampMin = "1"))
	float SmoothingSpeed = 10.0f;

private:
	float Intensity = 0.5f;
	float Phase = 0.0f;
	float ReferenceSpeed = 250.0f;
	EBFMovementGait Gait = EBFMovementGait::Idle;
	FVector2D CurrentOffset = FVector2D::ZeroVector;
};
