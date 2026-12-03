#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Radio/BFRadioTypes.h"
#include "BFRadioReceiverComponent.generated.h"

class UAudioComponent;
class USoundBase;

DECLARE_MULTICAST_DELEGATE_OneParam(FBFOnReceiverPowerChanged, bool /*bOn*/);

/**
 * A radio receiver: dial, power, static and signal audio, discovery and (with a tape deck)
 * recording playback. Used by both the player's handheld radio (attached to the camera, so it
 * is directional) and the station radio (more sensitive, omnidirectional, has a tape deck).
 * Forward vector = antenna direction. Reception comes from UBFRadioSignalSubsystem.
 */
UCLASS(ClassGroup = (BlackFrequency), meta = (BlueprintSpawnableComponent))
class BLACKFREQUENCY_API UBFRadioReceiverComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UBFRadioReceiverComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Radio")
	void SetPoweredOn(bool bOn);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Radio")
	bool IsPoweredOn() const { return bPoweredOn; }

	/** Snaps to the band step and clamps to the FM band. */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Radio")
	void SetFrequency(float NewFrequency);

	/** Moves the dial by Steps band steps (negative = down). */
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Radio")
	void Tune(float Steps);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Radio")
	float GetFrequency() const { return Frequency; }

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Radio")
	const FBFRadioReception& GetReception() const { return Reception; }

	/** 0..1 progress towards discovering the locked signal (for the HUD). */
	float GetDiscoveryProgress() const;

	bool HasTapeDeck() const { return bHasTapeDeck; }

	/** Plays a recording through the tape deck. False if there is no deck or no such signal. */
	bool StartPlayback(FName SignalId);
	void StopPlayback();
	bool IsPlayingBack() const { return !PlaybackSignalId.IsNone(); }
	FName GetPlaybackSignal() const { return PlaybackSignalId; }
	const FText& GetPlaybackSubtitle() const { return PlaybackSubtitle; }

	FBFOnReceiverPowerChanged OnPowerChanged;

	/** Multiplies all received strength. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Radio", meta = (ClampMin = "0"))
	float Sensitivity = 1.0f;

	/** 0 = omnidirectional; 1 = signals behind the antenna are almost silent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Radio", meta = (ClampMin = "0", ClampMax = "1"))
	float Directivity = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Radio")
	bool bHasTapeDeck = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BlackFrequency|Radio")
	float StartFrequency = 100.0f;

	/** Looping static. Without it the radio is silent and only the HUD shows reception. */
	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Radio|Audio")
	TObjectPtr<USoundBase> StaticLoop;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Radio|Audio")
	TObjectPtr<USoundBase> PowerOnSound;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Radio|Audio")
	TObjectPtr<USoundBase> PowerOffSound;

	/** How long a recording without audio stays "playing" (subtitle only). */
	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Radio|Audio", meta = (ClampMin = "1"))
	float SilentPlaybackSeconds = 8.0f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UAudioComponent* MakeAudio(const TCHAR* Name);
	void UpdateReception(float DeltaTime);
	void UpdateAudio();
	void SetSignalSound(const TSoftObjectPtr<USoundBase>& Sound);

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> StaticAudio;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> SignalAudio;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> PlaybackAudio;

	bool bPoweredOn = false;
	float Frequency = 100.0f;
	FBFRadioReception Reception;
	FName LockedSignalId;
	float LockedTime = 0.0f;
	TSoftObjectPtr<USoundBase> CurrentSignalSound;

	FName PlaybackSignalId;
	FText PlaybackSubtitle;
	float PlaybackRemaining = 0.0f;
};
