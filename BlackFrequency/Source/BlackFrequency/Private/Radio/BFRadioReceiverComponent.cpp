#include "Radio/BFRadioReceiverComponent.h"

#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Logic/BFRadioMath.h"
#include "Radio/BFRadioSignalSubsystem.h"
#include "Sound/SoundBase.h"

namespace
{
	const BFLogic::Radio::FBand Band;
}

UBFRadioReceiverComponent::UBFRadioReceiverComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UBFRadioReceiverComponent::BeginPlay()
{
	Super::BeginPlay();
	Frequency = BFLogic::Radio::SnapFrequency(StartFrequency, Band);
	StaticAudio = MakeAudio(TEXT("RadioStatic"));
	SignalAudio = MakeAudio(TEXT("RadioSignal"));
	PlaybackAudio = MakeAudio(TEXT("RadioPlayback"));
	if (StaticLoop)
	{
		StaticAudio->SetSound(StaticLoop);
	}
}

void UBFRadioReceiverComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (UAudioComponent* Audio : {StaticAudio.Get(), SignalAudio.Get(), PlaybackAudio.Get()})
	{
		if (Audio)
		{
			Audio->Stop();
		}
	}
	Super::EndPlay(EndPlayReason);
}

UAudioComponent* UBFRadioReceiverComponent::MakeAudio(const TCHAR* Name)
{
	UAudioComponent* Audio = NewObject<UAudioComponent>(GetOwner(), MakeUniqueObjectName(GetOwner(), UAudioComponent::StaticClass(), FName(Name)));
	Audio->bAutoActivate = false;
	Audio->bAllowSpatialization = true;
	Audio->SetupAttachment(this);
	Audio->RegisterComponent();
	return Audio;
}

void UBFRadioReceiverComponent::SetPoweredOn(bool bOn)
{
	if (bPoweredOn == bOn)
	{
		return;
	}
	bPoweredOn = bOn;
	UGameplayStatics::PlaySoundAtLocation(this, bOn ? PowerOnSound.Get() : PowerOffSound.Get(), GetComponentLocation());
	if (!bOn)
	{
		Reception = FBFRadioReception();
		LockedSignalId = NAME_None;
		LockedTime = 0.0f;
		StopPlayback();
		if (StaticAudio)
		{
			StaticAudio->Stop();
		}
		if (SignalAudio)
		{
			SignalAudio->Stop();
		}
		CurrentSignalSound.Reset();
	}
	else if (StaticAudio && StaticAudio->GetSound())
	{
		StaticAudio->Play(); // audio components exist from BeginPlay on
	}
	OnPowerChanged.Broadcast(bPoweredOn);
}

void UBFRadioReceiverComponent::SetFrequency(float NewFrequency)
{
	Frequency = BFLogic::Radio::SnapFrequency(NewFrequency, Band);
}

void UBFRadioReceiverComponent::Tune(float Steps)
{
	SetFrequency(Frequency + Steps * Band.Step);
}

float UBFRadioReceiverComponent::GetDiscoveryProgress() const
{
	if (Reception.bDiscovered || LockedSignalId.IsNone())
	{
		return Reception.bDiscovered ? 1.0f : 0.0f;
	}
	return FMath::Clamp(LockedTime / BFLogic::Radio::DiscoveryHoldSeconds, 0.0f, 1.0f);
}

void UBFRadioReceiverComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bPoweredOn)
	{
		return;
	}

	if (IsPlayingBack())
	{
		PlaybackRemaining -= DeltaTime;
		const bool bAudioFinished = PlaybackAudio->GetSound() && !PlaybackAudio->IsPlaying();
		if (PlaybackRemaining <= 0.0f || bAudioFinished)
		{
			StopPlayback();
		}
	}

	UpdateReception(DeltaTime);
	UpdateAudio();
}

void UBFRadioReceiverComponent::UpdateReception(float DeltaTime)
{
	UBFRadioSignalSubsystem* Signals = UBFRadioSignalSubsystem::Get(this);
	if (!Signals)
	{
		return;
	}
	Reception = Signals->Evaluate(GetComponentLocation(), GetForwardVector(), Frequency, Sensitivity, Directivity);

	// Discovery: stay locked on the same signal for a moment.
	if (Reception.bLocked && Reception.SignalId == LockedSignalId)
	{
		LockedTime += DeltaTime;
	}
	else
	{
		LockedSignalId = Reception.bLocked ? Reception.SignalId : NAME_None;
		LockedTime = 0.0f;
	}
	if (!Reception.bDiscovered && !LockedSignalId.IsNone() && LockedTime >= BFLogic::Radio::DiscoveryHoldSeconds)
	{
		Signals->MarkDiscovered(LockedSignalId);
		Reception.bDiscovered = true;
		Reception.DisplayName = Signals->GetDisplayName(LockedSignalId);
	}
}

void UBFRadioReceiverComponent::SetSignalSound(const TSoftObjectPtr<USoundBase>& Sound)
{
	if (Sound == CurrentSignalSound)
	{
		return;
	}
	CurrentSignalSound = Sound;
	SignalAudio->Stop();
	// Synchronous load: acceptable for the prototype's few short clips (see KNOWN_LIMITATIONS.md).
	if (USoundBase* Loaded = Sound.IsNull() ? nullptr : Sound.LoadSynchronous())
	{
		SignalAudio->SetSound(Loaded);
		SignalAudio->Play();
	}
}

void UBFRadioReceiverComponent::UpdateAudio()
{
	if (!StaticAudio || !SignalAudio)
	{
		return;
	}
	const bool bDucked = IsPlayingBack(); // the tape is louder than the air
	if (StaticAudio->GetSound())
	{
		StaticAudio->SetVolumeMultiplier(FMath::Max(0.001f, Reception.StaticLevel * (bDucked ? 0.3f : 1.0f)));
	}
	SetSignalSound(Reception.Strength > 0.0f ? Reception.Audio : TSoftObjectPtr<USoundBase>());
	if (SignalAudio->GetSound())
	{
		SignalAudio->SetVolumeMultiplier(FMath::Max(0.001f, Reception.Strength * (bDucked ? 0.2f : 1.0f)));
	}
}

bool UBFRadioReceiverComponent::StartPlayback(FName SignalId)
{
	const UBFRadioSignalSubsystem* Signals = UBFRadioSignalSubsystem::Get(this);
	const FBFRadioSignalDefinition* Definition = Signals ? Signals->FindSignal(SignalId) : nullptr;
	if (!bHasTapeDeck || !Definition)
	{
		return false;
	}
	if (!bPoweredOn)
	{
		SetPoweredOn(true);
	}
	StopPlayback();

	// Recordings play their base content: a tape does not change when the story does.
	PlaybackSignalId = SignalId;
	PlaybackSubtitle = Definition->Subtitle;
	PlaybackRemaining = SilentPlaybackSeconds;
	if (USoundBase* Sound = Definition->Audio.IsNull() ? nullptr : Definition->Audio.LoadSynchronous())
	{
		PlaybackAudio->SetSound(Sound);
		PlaybackAudio->Play();
		const float Duration = Sound->GetDuration();
		PlaybackRemaining = Duration > 0.0f && Duration < INDEFINITELY_LOOPING_DURATION ? Duration + 0.25f : SilentPlaybackSeconds;
	}
	return true;
}

void UBFRadioReceiverComponent::StopPlayback()
{
	if (PlaybackAudio)
	{
		PlaybackAudio->Stop();
		PlaybackAudio->SetSound(nullptr);
	}
	PlaybackSignalId = NAME_None;
	PlaybackSubtitle = FText::GetEmpty();
	PlaybackRemaining = 0.0f;
}
