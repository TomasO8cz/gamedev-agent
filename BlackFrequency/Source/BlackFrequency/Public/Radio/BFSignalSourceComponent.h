#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "BFSignalSourceComponent.generated.h"

/**
 * Gives a ranged radio signal a position in the world (a transmitter, a body with a walkie-
 * talkie, THE LISTENER). Signals with Range > 0 are only heard while their source exists.
 */
UCLASS(ClassGroup = (BlackFrequency), meta = (BlueprintSpawnableComponent))
class BLACKFREQUENCY_API UBFSignalSourceComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	/** Must match an FBFRadioSignalDefinition SignalId. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Radio")
	FName SignalId;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
