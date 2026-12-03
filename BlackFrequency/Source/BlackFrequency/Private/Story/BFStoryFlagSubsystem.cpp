#include "Story/BFStoryFlagSubsystem.h"

#include "BlackFrequency.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "SaveSystem/BFSaveGame.h"

namespace
{
	const FName RecordKey(TEXT("StoryFlags"));
}

UBFStoryFlagSubsystem* UBFStoryFlagSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UBFStoryFlagSubsystem>() : nullptr;
}

void UBFStoryFlagSubsystem::SetFlag(FName Flag, int32 Value)
{
	if (Flag.IsNone())
	{
		return;
	}
	const int32* Existing = Flags.Find(Flag);
	if (Existing && *Existing == Value)
	{
		return;
	}
	Flags.Add(Flag, Value);
	UE_LOG(LogBlackFrequency, Log, TEXT("Story flag %s = %d"), *Flag.ToString(), Value);
	OnFlagChanged.Broadcast(Flag, Value);
}

int32 UBFStoryFlagSubsystem::GetFlag(FName Flag) const
{
	const int32* Value = Flags.Find(Flag);
	return Value ? *Value : 0;
}

bool UBFStoryFlagSubsystem::EvaluateCondition(const FBFFlagCondition& Condition) const
{
	return BFLogic::Compare(GetFlag(Condition.Flag), static_cast<BFLogic::ECompare>(Condition.Comparison), Condition.Value);
}

bool UBFStoryFlagSubsystem::EvaluateAll(const TArray<FBFFlagCondition>& Conditions) const
{
	for (const FBFFlagCondition& Condition : Conditions)
	{
		if (!EvaluateCondition(Condition))
		{
			return false;
		}
	}
	return true;
}

void UBFStoryFlagSubsystem::WriteSaveData(UBFSaveGame& Save) const
{
	FBFStoryFlagSaveData Data;
	Data.Flags = Flags;
	Save.WriteRecord(RecordKey, Data);
}

void UBFStoryFlagSubsystem::ReadSaveData(const UBFSaveGame& Save)
{
	FBFStoryFlagSaveData Data;
	Save.ReadRecord(RecordKey, Data);
	Flags = MoveTemp(Data.Flags);
	OnFlagsRestored.Broadcast();
}
