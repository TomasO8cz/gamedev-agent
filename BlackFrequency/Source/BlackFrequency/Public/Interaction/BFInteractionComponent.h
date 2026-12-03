#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BFInteractionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBFOnInteractionFocusChanged, AActor*, NewFocus);

/**
 * Finds the IBFInteractable the owning pawn is looking at with a line trace from the
 * controller's view point on the Interaction channel, and forwards the Interact action to it.
 * Has no knowledge of doors, switches or any other concrete object.
 */
UCLASS(ClassGroup = (BlackFrequency), meta = (BlueprintSpawnableComponent))
class BLACKFREQUENCY_API UBFInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBFInteractionComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Interacts with the current focus. Re-traces first so the target is never stale. */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Interaction")
	bool TryInteract();

	/** Disabled while inspecting, in menus or in cutscenes. Clears the focus. */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Interaction")
	void SetInteractionEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Interaction")
	AActor* GetFocusedActor() const { return FocusedActor.Get(); }

	/** Prompt for the current focus; empty when nothing is focused. */
	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Interaction")
	FText GetFocusPrompt() const;

	UPROPERTY(BlueprintAssignable, Category = "BlackFrequency|Interaction")
	FBFOnInteractionFocusChanged OnFocusChanged;

	/** Maximum reach from the camera, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Interaction", meta = (ClampMin = "50", ClampMax = "1000"))
	float InteractionDistance = 220.0f;

	/** Seconds between focus traces. The Interact action always re-traces immediately. */
	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Interaction", meta = (ClampMin = "0"))
	float TraceInterval = 0.05f;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Interaction|Debug")
	bool bDrawDebugTrace = false;

protected:
	virtual void BeginPlay() override;

private:
	void UpdateFocus();
	AActor* TraceForInteractable() const;
	void SetFocus(AActor* NewFocus);

	TWeakObjectPtr<AActor> FocusedActor;
	float TimeSinceTrace = 0.0f;
	bool bInteractionEnabled = true;
};
