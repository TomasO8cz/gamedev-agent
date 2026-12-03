#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Story/BFStoryTypes.h"
#include "BFRadioTypes.generated.h"

class USoundBase;

/** Signal categories (affects HUD labelling, Horror Director hooks and playback). */
UENUM(BlueprintType)
enum class EBFSignalType : uint8
{
	Broadcast,
	VoiceRecording,
	NumberStation,
	Distress,
	Unknown,
	/** Not a transmission at all: interference shaped like one (THE LISTENER). */
	Anomaly
};

/** Optional reply the player can transmit while locked onto a signal. */
USTRUCT(BlueprintType)
struct BLACKFREQUENCY_API FBFSignalResponse
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Response")
	bool bEnabled = false;

	/** Verb on the radio panel, e.g. "Answer". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Response")
	FText Prompt;

	/** Story flag written when the player responds. Endings read these. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Response")
	FName FlagToSet;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Response")
	int32 FlagValue = 1;

	/** Shown after responding. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Response", meta = (MultiLine = true))
	FText ReplySubtitle;

	/** One response only (most story responses). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Response")
	bool bOnce = true;
};

/**
 * Story-driven alternative content. The first variant whose conditions all pass replaces the
 * base audio/subtitle (and optionally moves the signal) - this is how story events modify
 * transmissions without any code (set a flag -> the broadcast changes).
 */
USTRUCT(BlueprintType)
struct BLACKFREQUENCY_API FBFRadioSignalVariant
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variant")
	TArray<FBFFlagCondition> Conditions;

	/** > 0 moves the signal to this frequency (MHz). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variant")
	float FrequencyOverride = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variant")
	TSoftObjectPtr<USoundBase> Audio;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variant", meta = (MultiLine = true))
	FText Subtitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variant", meta = (ClampMin = "0"))
	float StrengthMultiplier = 1.0f;
};

/**
 * One radio signal. Rows of a DT_RadioSignals data table (assigned in Project Settings ->
 * BLACK FREQUENCY Radio) or registered from code. The row name is the signal ID unless SignalId
 * is set.
 */
USTRUCT(BlueprintType)
struct BLACKFREQUENCY_API FBFRadioSignalDefinition : public FTableRowBase
{
	GENERATED_BODY()

	/** Unique ID. Leave empty in a data table to use the row name. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal")
	FName SignalId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal")
	EBFSignalType Type = EBFSignalType::Broadcast;

	/** MHz. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Reception")
	float Frequency = 100.0f;

	/** How far off-frequency (MHz) the signal can still be heard faintly. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Reception", meta = (ClampMin = "0.01"))
	float HalfBandwidth = 0.25f;

	/** 0..1 strength at the source / everywhere for broadcasts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Reception", meta = (ClampMin = "0", ClampMax = "1"))
	float BaseStrength = 1.0f;

	/**
	 * Range in cm. 0 = heard everywhere (no direction, cannot be triangulated). > 0 requires a
	 * UBFSignalSourceComponent with this SignalId in the level; strength then depends on
	 * distance and on where the antenna points.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Reception", meta = (ClampMin = "0"))
	float Range = 0.0f;

	/** False = not on the air; only playable as a recording (e.g. the contents of a cassette). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Reception")
	bool bOnAir = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Content")
	TSoftObjectPtr<USoundBase> Audio;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Content", meta = (MultiLine = true))
	FText Subtitle;

	/** The signal exists only while all conditions pass. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Story")
	TArray<FBFFlagCondition> AvailableWhen;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Story")
	TArray<FBFRadioSignalVariant> Variants;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Story")
	FBFSignalResponse Response;

	/** Optional story flag set to 1 when the signal is discovered. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Story")
	FName DiscoveredFlag;

	/** Discovered copies can be replayed from a tape deck (voice recordings). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Content")
	bool bCanBeReplayed = false;
};

/** A signal after story conditions and variants have been applied. */
struct FBFResolvedSignal
{
	float Frequency = 0.0f;
	float StrengthMultiplier = 1.0f;
	TSoftObjectPtr<USoundBase> Audio;
	FText Subtitle;
};

/** What a receiver hears right now (the strongest signal at its frequency). */
USTRUCT(BlueprintType)
struct BLACKFREQUENCY_API FBFRadioReception
{
	GENERATED_BODY()

	/** None when only static is heard. */
	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	FName SignalId;

	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	EBFSignalType Type = EBFSignalType::Broadcast;

	/** The signal's name once discovered, otherwise a generic label. */
	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	FText DisplayName;

	/** Full subtitle; the UI garbles it according to Strength. */
	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	FText Subtitle;

	/** Effective strength after interference, 0..1. */
	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	float Strength = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	float Interference = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	float StaticLevel = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	bool bLocked = false;

	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	bool bDiscovered = false;

	/** A response is available right now. */
	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	bool bCanRespond = false;

	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	FText ResponsePrompt;

	/** The signal has a position (can be triangulated). */
	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	bool bHasSource = false;

	TSoftObjectPtr<USoundBase> Audio;
};

USTRUCT()
struct BLACKFREQUENCY_API FBFRadioSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FName> Discovered;

	UPROPERTY()
	TArray<FName> Located;

	UPROPERTY()
	TArray<FName> Responded;
};
