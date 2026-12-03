#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Logic/BFFrequencyPuzzle.h"
#include "BFFrequencyPuzzle.generated.h"

class ABFDoor;
class ABFRadio;
class USoundBase;

/**
 * "Tune the station radio to these frequencies, in order." Watches one radio; when solved it
 * sets SolvedFlag and unlocks its doors. Its state is derived from SolvedFlag, so a save/load
 * needs nothing extra (see PROJECT_ARCHITECTURE.md). Rules: Logic/BFFrequencyPuzzle.h.
 */
UCLASS(Blueprintable)
class BLACKFREQUENCY_API ABFFrequencyPuzzle : public AActor
{
	GENERATED_BODY()

public:
	ABFFrequencyPuzzle();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Puzzle")
	bool IsSolved() const { return State.bSolved; }

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Puzzle")
	int32 GetStepIndex() const { return State.StepIndex; }

	/** MHz, in order. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Puzzle")
	TArray<float> TargetFrequencies;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Puzzle", meta = (ClampMin = "0.01"))
	float Tolerance = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Puzzle", meta = (ClampMin = "0.1"))
	float HoldSeconds = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Puzzle")
	TObjectPtr<ABFRadio> WatchedRadio;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Puzzle")
	FName SolvedFlag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Puzzle")
	TArray<TObjectPtr<ABFDoor>> DoorsToUnlock;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Puzzle|Audio")
	TObjectPtr<USoundBase> StepSound;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Puzzle|Audio")
	TObjectPtr<USoundBase> SolvedSound;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Applies the state implied by SolvedFlag (BeginPlay and after loads). */
	void SyncFromFlags();
	void ApplySolved(bool bSolved);

	BFLogic::FFrequencyPuzzleState State;
	FDelegateHandle FlagsRestoredHandle;
};
