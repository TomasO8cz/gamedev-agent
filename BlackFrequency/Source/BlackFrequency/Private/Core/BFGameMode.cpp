#include "Core/BFGameMode.h"

#include "BlackFrequency.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "Player/BFPlayerCharacter.h"
#include "Player/BFPlayerController.h"
#include "SaveSystem/BFSaveSubsystem.h"
#include "UI/BFHUD.h"
#include "World/BFTestStationBuilder.h"

ABFGameMode::ABFGameMode()
{
	DefaultPawnClass = ABFPlayerCharacter::StaticClass();
	PlayerControllerClass = ABFPlayerController::StaticClass();
	HUDClass = ABFHUD::StaticClass();
	TestStationClass = ABFTestStationBuilder::StaticClass();
}

AActor* ABFGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	if (AActor* Start = Super::ChoosePlayerStart_Implementation(Player))
	{
		return Start;
	}

	if (!bBuildTestStationInEmptyLevels || !TestStationClass)
	{
		return nullptr;
	}

	UWorld* World = GetWorld();
	ABFTestStationBuilder* Station = nullptr;
	for (TActorIterator<ABFTestStationBuilder> It(World); It; ++It)
	{
		Station = *It;
		break;
	}

	if (!Station)
	{
		UE_LOG(LogBlackFrequency, Log, TEXT("No PlayerStart found: spawning the prototype test station."));
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Station = World->SpawnActor<ABFTestStationBuilder>(TestStationClass, FTransform::Identity, Params);
	}

	if (!Station)
	{
		return nullptr;
	}
	Station->BuildIfNeeded();
	return Station->GetPlayerSpawnPoint();
}

void ABFGameMode::StartPlay()
{
	Super::StartPlay();

	// A load reopened this level: restore the player once it has been spawned and possessed.
	UBFSaveSubsystem* Saves = GetGameInstance() ? GetGameInstance()->GetSubsystem<UBFSaveSubsystem>() : nullptr;
	if (Saves && Saves->HasPendingLoad())
	{
		TWeakObjectPtr<UBFSaveSubsystem> WeakSaves = Saves;
		TWeakObjectPtr<UWorld> WeakWorld = GetWorld();
		GetWorldTimerManager().SetTimerForNextTick([WeakSaves, WeakWorld]()
		{
			if (WeakSaves.IsValid() && WeakWorld.IsValid())
			{
				WeakSaves->ApplyPendingLoad(WeakWorld.Get());
			}
		});
	}
}
