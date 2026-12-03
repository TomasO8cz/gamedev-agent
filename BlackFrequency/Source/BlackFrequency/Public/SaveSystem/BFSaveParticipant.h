#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BFSaveParticipant.generated.h"

class UBFSaveGame;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBFSaveParticipant : public UInterface
{
	GENERATED_BODY()
};

/**
 * Anything that persists game progress: game-instance subsystems and components on the player
 * pawn implement this. Each participant serialises its own USTRUCT into a keyed record of
 * UBFSaveGame, so the save system never needs to know about inventory, radio or story types.
 */
class BLACKFREQUENCY_API IBFSaveParticipant
{
	GENERATED_BODY()

public:
	/** Lower values are restored first (flags before the systems that read them). */
	virtual int32 GetLoadOrder() const { return 100; }

	virtual void WriteSaveData(UBFSaveGame& Save) const {}
	virtual void ReadSaveData(const UBFSaveGame& Save) {}
};
