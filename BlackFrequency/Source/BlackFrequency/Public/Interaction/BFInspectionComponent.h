#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BFInspectionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBFOnInspectionStateChanged, bool, bIsInspecting);

/**
 * Holds an IBFInspectable actor in front of the camera and lets the player rotate it.
 * Confirm takes it (if CanBeTaken), Cancel puts it back exactly where it was.
 * The actor itself is moved; collision is disabled while it is held and restored afterwards.
 */
UCLASS(ClassGroup = (BlackFrequency), meta = (BlueprintSpawnableComponent))
class BLACKFREQUENCY_API UBFInspectionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBFInspectionComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Starts inspecting Target. Fails if already inspecting or Target is not IBFInspectable. */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Inspection")
	bool BeginInspection(AActor* Target);

	/** Take the object if allowed, otherwise behaves like Cancel. */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Inspection")
	void ConfirmInspection();

	/** Put the object back. */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Inspection")
	void CancelInspection();

	/** Rotate input in the same units as look input (already sensitivity-scaled). */
	void AddInspectRotation(const FVector2D& Input);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Inspection")
	bool IsInspecting() const { return InspectedActor.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Inspection")
	AActor* GetInspectedActor() const { return InspectedActor.Get(); }

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Inspection")
	bool CanTakeInspected() const;

	UPROPERTY(BlueprintAssignable, Category = "BlackFrequency|Inspection")
	FBFOnInspectionStateChanged OnInspectionStateChanged;

	/** Distance in front of the camera, in cm. */
	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Inspection", meta = (ClampMin = "10"))
	float HoldDistance = 40.0f;

	/** Degrees of object rotation per unit of look input. */
	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Inspection")
	float RotationRate = 2.5f;

	/** How quickly the object flies from its resting place to the hold point. */
	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Inspection", meta = (ClampMin = "1"))
	float MoveInterpSpeed = 14.0f;

private:
	void EndInspection(bool bTaken);
	bool GetViewPoint(FVector& OutLocation, FRotator& OutRotation) const;

	TWeakObjectPtr<AActor> InspectedActor;
	FTransform OriginalTransform;
	bool bOriginalCollisionEnabled = true;
	FQuat HeldRotation = FQuat::Identity;
	FVector CurrentLocation = FVector::ZeroVector;
};
