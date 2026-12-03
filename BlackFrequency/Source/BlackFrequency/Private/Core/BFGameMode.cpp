#include "Core/BFGameMode.h"

#include "BlackFrequency.h"
#include "EngineUtils.h"
#include "Player/BFPlayerCharacter.h"
#include "Player/BFPlayerController.h"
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
