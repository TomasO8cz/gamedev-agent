#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BFMessageSubsystem.generated.h"

/**
 * UI-agnostic channel for short on-screen messages ("The radio crackles..."). Gameplay code
 * posts here and never includes UI headers; the HUD listens. Keeps the Gameplay -> UI
 * dependency one-way (see PROJECT_ARCHITECTURE.md, "Module dependencies").
 */
UCLASS()
class BLACKFREQUENCY_API UBFMessageSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Messages")
	void PushMessage(const FText& Message, float DurationSeconds = 3.0f);

	DECLARE_MULTICAST_DELEGATE_TwoParams(FOnBFMessagePosted, const FText& /*Message*/, float /*Duration*/);
	FOnBFMessagePosted OnMessagePosted;

	/** Convenience: posts through the subsystem of WorldContext's world, if any. */
	static void Post(const UObject* WorldContext, const FText& Message, float DurationSeconds = 3.0f);
};
