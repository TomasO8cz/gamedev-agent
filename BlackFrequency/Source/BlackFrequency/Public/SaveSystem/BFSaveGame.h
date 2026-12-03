#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "BFSaveGame.generated.h"

/** One participant's data, serialised with tagged properties (tolerates added/removed fields). */
USTRUCT()
struct BLACKFREQUENCY_API FBFSaveRecord
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<uint8> Bytes;
};

/** Player placement, written by UBFSaveSubsystem itself. */
USTRUCT()
struct BLACKFREQUENCY_API FBFPlayerSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	FVector Location = FVector::ZeroVector;

	UPROPERTY()
	FRotator ControlRotation = FRotator::ZeroRotator;
};

/**
 * A save slot. Holds only plain data keyed by participant (never object pointers).
 * Bump CurrentVersion when a record's meaning changes and add a migration in UBFSaveSubsystem.
 */
UCLASS()
class BLACKFREQUENCY_API UBFSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 CurrentVersion = 1;

	UPROPERTY()
	int32 SaveVersion = 0;

	UPROPERTY()
	FDateTime Timestamp;

	/** Long package name of the level, e.g. /Game/BlackFrequency/Maps/L_TestStation. */
	UPROPERTY()
	FString MapPackage;

	UPROPERTY()
	TMap<FName, FBFSaveRecord> Records;

	template <typename TStruct>
	void WriteRecord(FName Key, const TStruct& Data)
	{
		FBFSaveRecord& Record = Records.FindOrAdd(Key);
		Record.Bytes.Reset();
		FMemoryWriter Writer(Record.Bytes, /*bIsPersistent*/ true);
		FObjectAndNameAsStringProxyArchive Archive(Writer, /*bLoadIfFindFails*/ false);
		TStruct::StaticStruct()->SerializeItem(Archive, const_cast<TStruct*>(&Data), nullptr);
	}

	/** False if the record is missing (e.g. an older save); Out is left unchanged then. */
	template <typename TStruct>
	bool ReadRecord(FName Key, TStruct& Out) const
	{
		const FBFSaveRecord* Record = Records.Find(Key);
		if (!Record || Record->Bytes.IsEmpty())
		{
			return false;
		}
		FMemoryReader Reader(Record->Bytes, /*bIsPersistent*/ true);
		FObjectAndNameAsStringProxyArchive Archive(Reader, /*bLoadIfFindFails*/ true);
		TStruct::StaticStruct()->SerializeItem(Archive, &Out, nullptr);
		return !Archive.IsError();
	}
};
