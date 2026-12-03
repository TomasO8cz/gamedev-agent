#include "Radio/BFRadioSignalSubsystem.h"

#include "BlackFrequency.h"
#include "Core/BFMessageSubsystem.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Logic/BFRadioMath.h"
#include "Radio/BFRadioInterferenceComponent.h"
#include "Radio/BFRadioSettings.h"
#include "Radio/BFSignalSourceComponent.h"
#include "SaveSystem/BFSaveGame.h"
#include "Story/BFStoryFlagSubsystem.h"

#define LOCTEXT_NAMESPACE "BFRadioSignals"

namespace
{
	const FName RecordKey(TEXT("Radio"));
}

UBFRadioSignalSubsystem* UBFRadioSignalSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UBFRadioSignalSubsystem>() : nullptr;
}

void UBFRadioSignalSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	// Flags must exist before conditions are evaluated.
	Collection.InitializeDependency(UBFStoryFlagSubsystem::StaticClass());
	Super::Initialize(Collection);

	const UBFRadioSettings* Settings = GetDefault<UBFRadioSettings>();
	if (UDataTable* Table = Settings ? Settings->SignalTable.LoadSynchronous() : nullptr)
	{
		Table->ForeachRow<FBFRadioSignalDefinition>(TEXT("BFRadioSignals"),
			[this](const FName& RowName, const FBFRadioSignalDefinition& Row)
			{
				FBFRadioSignalDefinition Definition = Row;
				if (Definition.SignalId.IsNone())
				{
					Definition.SignalId = RowName;
				}
				RegisterSignal(Definition);
			});
		UE_LOG(LogBlackFrequency, Log, TEXT("Radio: loaded %d signals from %s"), Signals.Num(), *Table->GetName());
	}
}

void UBFRadioSignalSubsystem::RegisterSignal(const FBFRadioSignalDefinition& Definition)
{
	if (Definition.SignalId.IsNone())
	{
		UE_LOG(LogBlackFrequency, Warning, TEXT("Radio: ignoring a signal without SignalId."));
		return;
	}
	Signals.Add(Definition.SignalId, Definition);
}

const FBFRadioSignalDefinition* UBFRadioSignalSubsystem::FindSignal(FName SignalId) const
{
	return Signals.Find(SignalId);
}

bool UBFRadioSignalSubsystem::ResolveSignal(FName SignalId, FBFResolvedSignal& Out) const
{
	const FBFRadioSignalDefinition* Definition = Signals.Find(SignalId);
	if (!Definition)
	{
		return false;
	}
	const UBFStoryFlagSubsystem* Flags = GetGameInstance()->GetSubsystem<UBFStoryFlagSubsystem>();
	if (Flags && !Flags->EvaluateAll(Definition->AvailableWhen))
	{
		return false;
	}

	Out.Frequency = Definition->Frequency;
	Out.StrengthMultiplier = 1.0f;
	Out.Audio = Definition->Audio;
	Out.Subtitle = Definition->Subtitle;

	for (const FBFRadioSignalVariant& Variant : Definition->Variants)
	{
		if (Flags && Flags->EvaluateAll(Variant.Conditions))
		{
			if (Variant.FrequencyOverride > 0.0f)
			{
				Out.Frequency = Variant.FrequencyOverride;
			}
			Out.StrengthMultiplier = Variant.StrengthMultiplier;
			if (!Variant.Audio.IsNull())
			{
				Out.Audio = Variant.Audio;
			}
			if (!Variant.Subtitle.IsEmpty())
			{
				Out.Subtitle = Variant.Subtitle;
			}
			break; // first matching variant wins
		}
	}
	return true;
}

void UBFRadioSignalSubsystem::RegisterSource(UBFSignalSourceComponent* Source)
{
	if (Source && !Source->SignalId.IsNone())
	{
		Sources.Add(Source->SignalId, Source);
	}
}

void UBFRadioSignalSubsystem::UnregisterSource(UBFSignalSourceComponent* Source)
{
	if (Source && Sources.FindRef(Source->SignalId).Get() == Source)
	{
		Sources.Remove(Source->SignalId);
	}
}

void UBFRadioSignalSubsystem::RegisterInterference(UBFRadioInterferenceComponent* Emitter)
{
	Emitters.AddUnique(Emitter);
}

void UBFRadioSignalSubsystem::UnregisterInterference(UBFRadioInterferenceComponent* Emitter)
{
	Emitters.Remove(Emitter);
}

bool UBFRadioSignalSubsystem::GetSourceLocation(FName SignalId, FVector& OutLocation) const
{
	const UBFSignalSourceComponent* Source = Sources.FindRef(SignalId).Get();
	if (!Source)
	{
		return false;
	}
	OutLocation = Source->GetComponentLocation();
	return true;
}

float UBFRadioSignalSubsystem::GetInterferenceAt(const FVector& Location) const
{
	float Total = 0.0f;
	for (const TWeakObjectPtr<UBFRadioInterferenceComponent>& Weak : Emitters)
	{
		const UBFRadioInterferenceComponent* Emitter = Weak.Get();
		if (Emitter && Emitter->bActive)
		{
			const float Distance = static_cast<float>(FVector::Dist(Location, Emitter->GetComponentLocation()));
			Total = BFLogic::Radio::CombineInterference(Total, BFLogic::Radio::InterferenceAt(Distance, Emitter->Radius, Emitter->Strength));
		}
	}
	return Total;
}

FBFRadioReception UBFRadioSignalSubsystem::Evaluate(const FVector& Location, const FVector& Facing, float Frequency, float Sensitivity, float Directivity) const
{
	FBFRadioReception Result;
	Result.Interference = GetInterferenceAt(Location);

	const FVector Facing2D = Facing.GetSafeNormal2D();
	const FBFRadioSignalDefinition* Best = nullptr;
	FBFResolvedSignal BestResolved;

	for (const TPair<FName, FBFRadioSignalDefinition>& Pair : Signals)
	{
		const FBFRadioSignalDefinition& Definition = Pair.Value;
		FBFResolvedSignal Resolved;
		if (!Definition.bOnAir || !ResolveSignal(Pair.Key, Resolved))
		{
			continue;
		}
		const float Tuning = BFLogic::Radio::TuningResponse(Frequency, Resolved.Frequency, Definition.HalfBandwidth);
		if (Tuning <= 0.0f)
		{
			continue;
		}

		float DistanceFactor = 1.0f;
		float Directional = 1.0f;
		bool bHasSource = false;
		if (Definition.Range > 0.0f)
		{
			FVector SourceLocation;
			if (!GetSourceLocation(Pair.Key, SourceLocation))
			{
				continue; // ranged signal without a transmitter in this level
			}
			bHasSource = true;
			const FVector Delta = SourceLocation - Location;
			DistanceFactor = BFLogic::Radio::DistanceFactor(static_cast<float>(Delta.Size()), Definition.Range);
			const float CosAngle = static_cast<float>(FVector::DotProduct(Facing2D, Delta.GetSafeNormal2D()));
			Directional = BFLogic::Radio::DirectionalGain(CosAngle, Directivity);
		}

		const float Raw = BFLogic::Radio::ReceptionStrength(Definition.BaseStrength * Resolved.StrengthMultiplier, Tuning, DistanceFactor, Directional, Sensitivity);
		const float Effective = BFLogic::Radio::EffectiveStrength(Raw, Result.Interference);
		if (Effective > Result.Strength)
		{
			Result.Strength = Effective;
			Result.bHasSource = bHasSource;
			Best = &Definition;
			BestResolved = Resolved;
		}
	}

	Result.StaticLevel = BFLogic::Radio::StaticLevel(Result.Strength, Result.Interference);
	if (Best && Result.Strength > 0.0f)
	{
		Result.SignalId = Best->SignalId;
		Result.Type = Best->Type;
		Result.bLocked = BFLogic::Radio::IsLocked(Result.Strength);
		Result.bDiscovered = IsDiscovered(Best->SignalId);
		Result.DisplayName = GetDisplayName(Best->SignalId);
		Result.Subtitle = BestResolved.Subtitle;
		Result.Audio = BestResolved.Audio;
		const bool bResponseOpen = Best->Response.bEnabled && !(Best->Response.bOnce && HasResponded(Best->SignalId));
		Result.bCanRespond = Result.bLocked && bResponseOpen;
		Result.ResponsePrompt = Best->Response.Prompt;
	}
	return Result;
}

void UBFRadioSignalSubsystem::MarkDiscovered(FName SignalId)
{
	const FBFRadioSignalDefinition* Definition = Signals.Find(SignalId);
	if (!Definition || Discovered.Contains(SignalId))
	{
		return;
	}
	Discovered.Add(SignalId);
	if (UBFStoryFlagSubsystem* Flags = GetGameInstance()->GetSubsystem<UBFStoryFlagSubsystem>())
	{
		Flags->SetFlag(Definition->DiscoveredFlag, 1);
	}
	UBFMessageSubsystem::Post(GetGameInstance()->GetWorld(),
		FText::Format(LOCTEXT("Discovered", "Signal logged: {0}"), Definition->DisplayName), 3.0f);
	OnSignalDiscovered.Broadcast(SignalId);
}

bool UBFRadioSignalSubsystem::Respond(FName SignalId, FText& OutReply)
{
	const FBFRadioSignalDefinition* Definition = Signals.Find(SignalId);
	if (!Definition || !Definition->Response.bEnabled || (Definition->Response.bOnce && Responded.Contains(SignalId)))
	{
		return false;
	}
	Responded.Add(SignalId);
	if (UBFStoryFlagSubsystem* Flags = GetGameInstance()->GetSubsystem<UBFStoryFlagSubsystem>())
	{
		Flags->SetFlag(Definition->Response.FlagToSet, Definition->Response.FlagValue);
	}
	OutReply = Definition->Response.ReplySubtitle;
	return true;
}

void UBFRadioSignalSubsystem::MarkLocated(FName SignalId, const FVector& EstimatedLocation)
{
	if (!Signals.Contains(SignalId))
	{
		return;
	}
	Located.Add(SignalId);
	OnSignalLocated.Broadcast(SignalId, EstimatedLocation);
}

TArray<FName> UBFRadioSignalSubsystem::GetReplayableRecordings() const
{
	TArray<FName> Result;
	for (const FName& Id : Discovered)
	{
		const FBFRadioSignalDefinition* Definition = Signals.Find(Id);
		if (Definition && Definition->bCanBeReplayed)
		{
			Result.Add(Id);
		}
	}
	Result.Sort(FNameLexicalLess());
	return Result;
}

FText UBFRadioSignalSubsystem::GetTypeLabel(EBFSignalType Type)
{
	switch (Type)
	{
	case EBFSignalType::Broadcast:      return LOCTEXT("Broadcast", "Broadcast");
	case EBFSignalType::VoiceRecording: return LOCTEXT("Voice", "Voice transmission");
	case EBFSignalType::NumberStation:  return LOCTEXT("Numbers", "Number sequence");
	case EBFSignalType::Distress:       return LOCTEXT("Distress", "Distress call");
	case EBFSignalType::Anomaly:        return LOCTEXT("Anomaly", "???");
	case EBFSignalType::Unknown:
	default:                            return LOCTEXT("Unknown", "Unknown transmission");
	}
}

FText UBFRadioSignalSubsystem::GetDisplayName(FName SignalId) const
{
	const FBFRadioSignalDefinition* Definition = Signals.Find(SignalId);
	if (!Definition)
	{
		return FText::GetEmpty();
	}
	return IsDiscovered(SignalId) ? Definition->DisplayName : GetTypeLabel(Definition->Type);
}

void UBFRadioSignalSubsystem::WriteSaveData(UBFSaveGame& Save) const
{
	FBFRadioSaveData Data;
	Data.Discovered = Discovered.Array();
	Data.Located = Located.Array();
	Data.Responded = Responded.Array();
	Save.WriteRecord(RecordKey, Data);
}

void UBFRadioSignalSubsystem::ReadSaveData(const UBFSaveGame& Save)
{
	FBFRadioSaveData Data;
	Save.ReadRecord(RecordKey, Data);
	Discovered = TSet<FName>(Data.Discovered);
	Located = TSet<FName>(Data.Located);
	Responded = TSet<FName>(Data.Responded);
}

#undef LOCTEXT_NAMESPACE
