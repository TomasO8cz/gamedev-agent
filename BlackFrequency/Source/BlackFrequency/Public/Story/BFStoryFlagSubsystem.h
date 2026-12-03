#pragma once

#include "CoreMinimal.h"
#include "SaveSystem/BFSaveParticipant.h"
#include "Story/BFStoryTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BFStoryFlagSubsystem.generated.h"

USTRUCT()
struct BLACKFREQUENCY_API FBFStoryFlagSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FName, int32> Flags;
};

/**
 * The single source of truth for story state: named integer flags. Story events write them;
 * the radio, puzzles and (later) the Horror Director and endings read them. Systems derive
 * their state from flags instead of saving it twice.
 */
UCLASS()
class BLACKFREQUENCY_API UBFStoryFlagSubsystem : public UGameInstanceSubsystem, public IBFSaveParticipant
{
	GENERATED_BODY()

public:
	static UBFStoryFlagSubsystem* Get(const UObject* WorldContext);

	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Story")
	void SetFlag(FName Flag, int32 Value = 1);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Story")
	int32 GetFlag(FName Flag) const;

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Story")
	bool IsFlagSet(FName Flag) const { return GetFlag(Flag) > 0; }

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Story")
	bool EvaluateCondition(const FBFFlagCondition& Condition) const;

	/** True if every condition passes (an empty list passes). */
	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Story")
	bool EvaluateAll(const TArray<FBFFlagCondition>& Conditions) const;

	DECLARE_MULTICAST_DELEGATE_TwoParams(FOnBFFlagChanged, FName /*Flag*/, int32 /*Value*/);
	FOnBFFlagChanged OnFlagChanged;

	/** Fired after a load replaced all flags. */
	DECLARE_MULTICAST_DELEGATE(FOnBFFlagsRestored);
	FOnBFFlagsRestored OnFlagsRestored;

	virtual int32 GetLoadOrder() const override { return 0; }
	virtual void WriteSaveData(UBFSaveGame& Save) const override;
	virtual void ReadSaveData(const UBFSaveGame& Save) override;

private:
	TMap<FName, int32> Flags;
};
