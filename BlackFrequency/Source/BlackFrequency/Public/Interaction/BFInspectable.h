#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BFInspectable.generated.h"

class APawn;

UINTERFACE(MinimalAPI, Blueprintable)
class UBFInspectable : public UInterface
{
	GENERATED_BODY()
};

/** An object that can be held up and rotated in front of the camera (UBFInspectionComponent). */
class BLACKFREQUENCY_API IBFInspectable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "BlackFrequency|Inspection")
	FText GetInspectionTitle() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "BlackFrequency|Inspection")
	FText GetInspectionDescription() const;

	/** True if confirming the inspection takes the object (pickups); false = look only. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "BlackFrequency|Inspection")
	bool CanBeTaken() const;

	/** Called after the object has been returned to its place (or before it is taken). */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "BlackFrequency|Inspection")
	void OnInspectionFinished(APawn* InspectingPawn, bool bTaken);
};
