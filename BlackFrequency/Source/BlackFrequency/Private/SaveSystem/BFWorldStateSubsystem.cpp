#include "SaveSystem/BFWorldStateSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "SaveSystem/BFSaveGame.h"

namespace
{
	const FName RecordKey(TEXT("WorldState"));
}

UBFWorldStateSubsystem* UBFWorldStateSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UBFWorldStateSubsystem>() : nullptr;
}

void UBFWorldStateSubsystem::MarkConsumed(FName Id)
{
	if (!Id.IsNone())
	{
		ConsumedIds.Add(Id);
	}
}

void UBFWorldStateSubsystem::WriteSaveData(UBFSaveGame& Save) const
{
	FBFWorldStateSaveData Data;
	Data.ConsumedIds = ConsumedIds.Array();
	Save.WriteRecord(RecordKey, Data);
}

void UBFWorldStateSubsystem::ReadSaveData(const UBFSaveGame& Save)
{
	FBFWorldStateSaveData Data;
	Save.ReadRecord(RecordKey, Data);
	ConsumedIds = TSet<FName>(Data.ConsumedIds);
	OnRestored.Broadcast();
}
