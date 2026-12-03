#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BFSaveSubsystem.generated.h"

class IBFSaveParticipant;
class UBFSaveGame;

/**
 * Saves and loads game progress (see PROJECT_ARCHITECTURE.md, "Save architecture").
 *
 * Load sequence: read the slot -> restore game-instance participants (flags, world state,
 * radio) immediately, because they survive the level change -> reload the saved level ->
 * on the first tick after it starts (ABFGameMode::StartPlay), restore the player pawn's
 * components and its position. Levels that were never saved to disk are restored in place.
 */
UCLASS()
class BLACKFREQUENCY_API UBFSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** The single manual slot used by the prototype pause menu. Prompt 5 adds more. */
	static const FString QuickSlot;

	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Save")
	bool SaveGame(const FString& SlotName);

	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Save")
	bool LoadGame(const FString& SlotName);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Save")
	bool DoesSaveExist(const FString& SlotName) const;

	bool HasPendingLoad() const { return PendingLoad != nullptr; }

	/** Restores pawn-level data once the reloaded level has a player. Called by the game mode. */
	void ApplyPendingLoad(UWorld* World);

	DECLARE_MULTICAST_DELEGATE(FOnBFGameLoaded);
	FOnBFGameLoaded OnGameLoaded;

private:
	void GatherInstanceParticipants(TArray<IBFSaveParticipant*>& Out) const;
	static void GatherPawnParticipants(APawn* Pawn, TArray<IBFSaveParticipant*>& Out);
	static void SortByLoadOrder(TArray<IBFSaveParticipant*>& Participants);
	static APawn* GetLocalPlayerPawn(const UWorld* World);
	static bool MigrateToCurrent(UBFSaveGame& Save);

	UPROPERTY(Transient)
	TObjectPtr<UBFSaveGame> PendingLoad;
};
