#pragma once

#include "CoreMinimal.h"
#include "Inventory/BFItemTypes.h"
#include "Radio/BFRadioTypes.h"

/**
 * PROTOTYPE ONLY. Item and signal definitions for the test station, written in code because
 * no data assets exist yet. Prompt 5 moves them into DT_Items / DT_RadioSignals (the radio
 * already reads a data table assigned in Project Settings -> Game -> BLACK FREQUENCY Radio).
 */
namespace BFPrototypeContent
{
	// Item IDs (also used by code: the flashlight and handheld radio require these).
	inline const FName FlashlightId = TEXT("Item_Flashlight");
	inline const FName HandheldRadioId = TEXT("Item_Radio_Handheld");

	// Story flags.
	inline const FName PuzzleSolvedFlag = TEXT("Puzzle_Closet_Solved");
	inline const FName UnknownAnsweredFlag = TEXT("Signal_Unknown_Answered");

	// Signals.
	inline const FName WeatherSignal = TEXT("SIG_Weather");
	inline const FName NumbersSignal = TEXT("SIG_Numbers");
	inline const FName TechnicianSignal = TEXT("SIG_Technician");
	inline const FName UnknownSignal = TEXT("SIG_Unknown");
	inline const FName TapeSignal = TEXT("SIG_Tape_Technician");

	BLACKFREQUENCY_API FBFItemData Flashlight();
	BLACKFREQUENCY_API FBFItemData Battery();
	BLACKFREQUENCY_API FBFItemData Bandage();
	BLACKFREQUENCY_API FBFItemData HandheldRadio();
	BLACKFREQUENCY_API FBFItemData Screwdriver();
	BLACKFREQUENCY_API FBFItemData Cassette();

	/** All test-station signals. */
	BLACKFREQUENCY_API TArray<FBFRadioSignalDefinition> Signals();
}
