#pragma once

#include "CoreMinimal.h"
#include "Radio/BFRadioTypes.h"
#include "SaveSystem/BFSaveParticipant.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BFRadioSignalSubsystem.generated.h"

class UBFRadioInterferenceComponent;
class UBFSignalSourceComponent;

/**
 * Owns every radio signal definition (data table + runtime registrations), the sources and
 * interference emitters in the world, and the player's discovery state. Receivers ask it what
 * they hear; it never plays audio itself. Rules: Logic/BFRadioMath.h.
 */
UCLASS()
class BLACKFREQUENCY_API UBFRadioSignalSubsystem : public UGameInstanceSubsystem, public IBFSaveParticipant
{
	GENERATED_BODY()

public:
	static UBFRadioSignalSubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Adds or replaces a signal. Definition.SignalId must be set. */
	void RegisterSignal(const FBFRadioSignalDefinition& Definition);
	const FBFRadioSignalDefinition* FindSignal(FName SignalId) const;

	/** Applies story conditions and variants. False if the signal does not exist right now. */
	bool ResolveSignal(FName SignalId, FBFResolvedSignal& Out) const;

	void RegisterSource(UBFSignalSourceComponent* Source);
	void UnregisterSource(UBFSignalSourceComponent* Source);
	void RegisterInterference(UBFRadioInterferenceComponent* Emitter);
	void UnregisterInterference(UBFRadioInterferenceComponent* Emitter);

	/** What a receiver at Location, antenna pointing along Facing, hears at Frequency. */
	FBFRadioReception Evaluate(const FVector& Location, const FVector& Facing, float Frequency, float Sensitivity, float Directivity) const;

	float GetInterferenceAt(const FVector& Location) const;
	bool GetSourceLocation(FName SignalId, FVector& OutLocation) const;

	void MarkDiscovered(FName SignalId);
	bool IsDiscovered(FName SignalId) const { return Discovered.Contains(SignalId); }

	/** Transmits the signal's response. False if none is available. */
	bool Respond(FName SignalId, FText& OutReply);
	bool HasResponded(FName SignalId) const { return Responded.Contains(SignalId); }

	void MarkLocated(FName SignalId, const FVector& EstimatedLocation);
	bool IsLocated(FName SignalId) const { return Located.Contains(SignalId); }

	/** Discovered signals that can be replayed from a tape deck, in a stable order. */
	TArray<FName> GetReplayableRecordings() const;

	/** Display name for UI: the real name once discovered, else a category label. */
	FText GetDisplayName(FName SignalId) const;

	DECLARE_MULTICAST_DELEGATE_OneParam(FOnBFSignalDiscovered, FName);
	FOnBFSignalDiscovered OnSignalDiscovered;

	DECLARE_MULTICAST_DELEGATE_TwoParams(FOnBFSignalLocated, FName, const FVector&);
	FOnBFSignalLocated OnSignalLocated;

	virtual int32 GetLoadOrder() const override { return 20; }
	virtual void WriteSaveData(UBFSaveGame& Save) const override;
	virtual void ReadSaveData(const UBFSaveGame& Save) override;

	static FText GetTypeLabel(EBFSignalType Type);

private:
	TMap<FName, FBFRadioSignalDefinition> Signals;
	TMap<FName, TWeakObjectPtr<UBFSignalSourceComponent>> Sources;
	TArray<TWeakObjectPtr<UBFRadioInterferenceComponent>> Emitters;
	TSet<FName> Discovered;
	TSet<FName> Located;
	TSet<FName> Responded;
};
