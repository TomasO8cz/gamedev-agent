#pragma once

#include "CoreMinimal.h"
#include "SaveSystem/BFSaveParticipant.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BFWorldStateSubsystem.generated.h"

USTRUCT()
struct BLACKFREQUENCY_API FBFWorldStateSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FName> ConsumedIds;
};

/**
 * Remembers one-shot world changes by stable ID, e.g. pickups that were taken. Placed actors
 * with a SaveId check it on BeginPlay and after a load, so taken items stay gone.
 */
UCLASS()
class BLACKFREQUENCY_API UBFWorldStateSubsystem : public UGameInstanceSubsystem, public IBFSaveParticipant
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|WorldState")
	void MarkConsumed(FName Id);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|WorldState")
	bool IsConsumed(FName Id) const { return !Id.IsNone() && ConsumedIds.Contains(Id); }

	/** Fired after a load replaced the state. */
	DECLARE_MULTICAST_DELEGATE(FOnBFWorldStateRestored);
	FOnBFWorldStateRestored OnRestored;

	static UBFWorldStateSubsystem* Get(const UObject* WorldContext);

	virtual int32 GetLoadOrder() const override { return 10; }
	virtual void WriteSaveData(UBFSaveGame& Save) const override;
	virtual void ReadSaveData(const UBFSaveGame& Save) override;

private:
	TSet<FName> ConsumedIds;
};
