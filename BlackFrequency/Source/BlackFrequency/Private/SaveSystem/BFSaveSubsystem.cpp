#include "SaveSystem/BFSaveSubsystem.h"

#include "BlackFrequency.h"
#include "Core/BFMessageSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "SaveSystem/BFSaveGame.h"
#include "SaveSystem/BFSaveParticipant.h"

#define LOCTEXT_NAMESPACE "BFSave"

const FString UBFSaveSubsystem::QuickSlot = TEXT("Slot_0");

namespace
{
	const FName PlayerRecordKey(TEXT("Player"));
	constexpr int32 UserIndex = 0;
}

APawn* UBFSaveSubsystem::GetLocalPlayerPawn(const UWorld* World)
{
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	return PC ? PC->GetPawn() : nullptr;
}

void UBFSaveSubsystem::GatherInstanceParticipants(TArray<IBFSaveParticipant*>& Out) const
{
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		for (UGameInstanceSubsystem* Subsystem : GameInstance->GetSubsystemArray<UGameInstanceSubsystem>())
		{
			if (IBFSaveParticipant* Participant = Cast<IBFSaveParticipant>(Subsystem))
			{
				Out.Add(Participant);
			}
		}
	}
}

void UBFSaveSubsystem::GatherPawnParticipants(APawn* Pawn, TArray<IBFSaveParticipant*>& Out)
{
	if (!Pawn)
	{
		return;
	}
	TInlineComponentArray<UActorComponent*> Components(Pawn);
	for (UActorComponent* Component : Components)
	{
		if (IBFSaveParticipant* Participant = Cast<IBFSaveParticipant>(Component))
		{
			Out.Add(Participant);
		}
	}
}

void UBFSaveSubsystem::SortByLoadOrder(TArray<IBFSaveParticipant*>& Participants)
{
	Participants.StableSort([](const IBFSaveParticipant& A, const IBFSaveParticipant& B) { return A.GetLoadOrder() < B.GetLoadOrder(); });
}

bool UBFSaveSubsystem::DoesSaveExist(const FString& SlotName) const
{
	return UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex);
}

bool UBFSaveSubsystem::SaveGame(const FString& SlotName)
{
	UWorld* World = GetWorld();
	UBFSaveGame* Save = Cast<UBFSaveGame>(UGameplayStatics::CreateSaveGameObject(UBFSaveGame::StaticClass()));
	if (!World || !Save)
	{
		return false;
	}

	Save->SaveVersion = UBFSaveGame::CurrentVersion;
	Save->Timestamp = FDateTime::UtcNow();
	Save->MapPackage = UWorld::RemovePIEPrefix(World->GetOutermost()->GetName());

	TArray<IBFSaveParticipant*> Participants;
	GatherInstanceParticipants(Participants);
	APawn* Pawn = GetLocalPlayerPawn(World);
	GatherPawnParticipants(Pawn, Participants);
	for (const IBFSaveParticipant* Participant : Participants)
	{
		Participant->WriteSaveData(*Save);
	}

	if (Pawn)
	{
		FBFPlayerSaveData Player;
		Player.Location = Pawn->GetActorLocation();
		Player.ControlRotation = Pawn->GetController() ? Pawn->GetController()->GetControlRotation() : Pawn->GetActorRotation();
		Save->WriteRecord(PlayerRecordKey, Player);
	}

	const bool bSaved = UGameplayStatics::SaveGameToSlot(Save, SlotName, UserIndex);
	UE_LOG(LogBlackFrequency, Log, TEXT("Save to %s: %s (%d participants)"), *SlotName, bSaved ? TEXT("ok") : TEXT("FAILED"), Participants.Num());
	UBFMessageSubsystem::Post(World, bSaved ? LOCTEXT("Saved", "Game saved.") : LOCTEXT("SaveFailed", "Saving failed."), 2.0f);
	return bSaved;
}

bool UBFSaveSubsystem::MigrateToCurrent(UBFSaveGame& Save)
{
	if (Save.SaveVersion > UBFSaveGame::CurrentVersion)
	{
		return false; // written by a newer build
	}
	// Version 1 is the first format. Add "if (Save.SaveVersion < N) { ...; Save.SaveVersion = N; }" steps here.
	Save.SaveVersion = UBFSaveGame::CurrentVersion;
	return true;
}

bool UBFSaveSubsystem::LoadGame(const FString& SlotName)
{
	UWorld* World = GetWorld();
	UBFSaveGame* Save = Cast<UBFSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, UserIndex));
	if (!World || !Save || !MigrateToCurrent(*Save))
	{
		UE_LOG(LogBlackFrequency, Warning, TEXT("Load from %s failed (missing, unreadable or newer version)."), *SlotName);
		UBFMessageSubsystem::Post(World, LOCTEXT("LoadFailed", "No usable save found."), 2.0f);
		return false;
	}

	// Game-instance state survives the level change, so restore it first; the reloaded level's
	// actors (pickups, puzzles) then read the correct state in their BeginPlay.
	TArray<IBFSaveParticipant*> Participants;
	GatherInstanceParticipants(Participants);
	SortByLoadOrder(Participants);
	for (IBFSaveParticipant* Participant : Participants)
	{
		Participant->ReadSaveData(*Save);
	}

	PendingLoad = Save;
	const bool bCanReload = !Save->MapPackage.IsEmpty() && FPackageName::DoesPackageExist(Save->MapPackage);
	if (bCanReload)
	{
		UGameplayStatics::OpenLevel(World, FName(*Save->MapPackage));
	}
	else
	{
		// An unsaved (transient) level cannot be reopened: restore in place.
		UE_LOG(LogBlackFrequency, Warning, TEXT("Level %s is not on disk; restoring in place. Save the level to get a clean reload."), *Save->MapPackage);
		ApplyPendingLoad(World);
	}
	return true;
}

void UBFSaveSubsystem::ApplyPendingLoad(UWorld* World)
{
	UBFSaveGame* Save = PendingLoad;
	PendingLoad = nullptr;
	if (!Save || !World)
	{
		return;
	}

	APawn* Pawn = GetLocalPlayerPawn(World);
	TArray<IBFSaveParticipant*> Participants;
	GatherPawnParticipants(Pawn, Participants);
	SortByLoadOrder(Participants);
	for (IBFSaveParticipant* Participant : Participants)
	{
		Participant->ReadSaveData(*Save);
	}

	FBFPlayerSaveData Player;
	if (Pawn && Save->ReadRecord(PlayerRecordKey, Player))
	{
		Pawn->SetActorLocation(Player.Location, false, nullptr, ETeleportType::TeleportPhysics);
		if (AController* Controller = Pawn->GetController())
		{
			Controller->SetControlRotation(Player.ControlRotation);
		}
	}

	OnGameLoaded.Broadcast();
	UBFMessageSubsystem::Post(World, LOCTEXT("Loaded", "Game loaded."), 2.0f);
}

#undef LOCTEXT_NAMESPACE
