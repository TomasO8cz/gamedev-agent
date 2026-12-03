#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "BFRadioSettings.generated.h"

class UDataTable;

/** Project Settings -> Game -> BLACK FREQUENCY Radio. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "BLACK FREQUENCY Radio"))
class BLACKFREQUENCY_API UBFRadioSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Data table of FBFRadioSignalDefinition rows (DT_RadioSignals). Optional. */
	UPROPERTY(Config, EditAnywhere, Category = "Signals", meta = (RequiredAssetDataTags = "RowStructure=/Script/BlackFrequency.BFRadioSignalDefinition"))
	TSoftObjectPtr<UDataTable> SignalTable;

	virtual FName GetCategoryName() const override { return TEXT("Game"); }
};
