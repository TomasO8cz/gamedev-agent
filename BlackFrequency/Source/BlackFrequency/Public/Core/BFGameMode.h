#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BFGameMode.generated.h"

class ABFTestStationBuilder;

/**
 * Prototype game mode. Sets the player classes, finishes loading a saved game once the level
 * has a player, and, while no level assets exist yet, builds the test transmission station in
 * any level that has no PlayerStart.
 */
UCLASS()
class BLACKFREQUENCY_API ABFGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABFGameMode();

	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void StartPlay() override;

protected:
	/** When the level has no PlayerStart, find or spawn the test station and start there. */
	UPROPERTY(EditDefaultsOnly, Category = "Prototype")
	bool bBuildTestStationInEmptyLevels = true;

	UPROPERTY(EditDefaultsOnly, Category = "Prototype")
	TSubclassOf<ABFTestStationBuilder> TestStationClass;
};
