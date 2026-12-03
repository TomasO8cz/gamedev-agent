#include "Radio/BFRadioOperatorComponent.h"

#include "BlackFrequency.h"
#include "Core/BFMessageSubsystem.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/Pawn.h"
#include "Inventory/BFInventoryComponent.h"
#include "Logic/BFRadioMath.h"
#include "Radio/BFRadio.h"
#include "Radio/BFRadioReceiverComponent.h"
#include "Radio/BFRadioSignalSubsystem.h"
#include "SaveSystem/BFSaveGame.h"

#define LOCTEXT_NAMESPACE "BFRadioOperator"

namespace
{
	const FName RecordKey(TEXT("RadioOperator"));
}

UBFRadioOperatorComponent::UBFRadioOperatorComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.2f; // only checks the operating distance
}

UBFRadioReceiverComponent* UBFRadioOperatorComponent::GetActiveReceiver() const
{
	if (ActiveStation)
	{
		return ActiveStation->GetReceiver();
	}
	return Handheld && Handheld->IsPoweredOn() ? Handheld.Get() : nullptr;
}

bool UBFRadioOperatorComponent::HasHandheldItem() const
{
	const UBFInventoryComponent* Inventory = GetOwner() ? GetOwner()->FindComponentByClass<UBFInventoryComponent>() : nullptr;
	return HandheldItemId.IsNone() || (Inventory && Inventory->HasItem(HandheldItemId));
}

void UBFRadioOperatorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (ActiveStation && GetOwner())
	{
		const float Distance = static_cast<float>(FVector::Dist(GetOwner()->GetActorLocation(), ActiveStation->GetActorLocation()));
		if (Distance > ActiveStation->OperatingRange)
		{
			EndOperating();
		}
	}
	// The handheld needs the item: if it was removed (dropped, used up), switch it off.
	if (Handheld && Handheld->IsPoweredOn() && !HasHandheldItem())
	{
		Handheld->SetPoweredOn(false);
	}
}

void UBFRadioOperatorComponent::BeginOperating(ABFRadio* Radio)
{
	if (!Radio || ActiveStation == Radio)
	{
		return;
	}
	ActiveStation = Radio;
	if (Handheld && Handheld->IsPoweredOn())
	{
		Handheld->SetPoweredOn(false); // two receivers at once would only be confusing
	}
	Radio->GetReceiver()->SetPoweredOn(true);
	OnOperatingChanged.Broadcast(true);
}

void UBFRadioOperatorComponent::EndOperating()
{
	if (!ActiveStation)
	{
		return;
	}
	// The station keeps playing when the player walks away: it is a sound source in the world.
	ActiveStation = nullptr;
	OnOperatingChanged.Broadcast(false);
}

void UBFRadioOperatorComponent::TogglePower()
{
	if (ActiveStation)
	{
		UBFRadioReceiverComponent* Receiver = ActiveStation->GetReceiver();
		Receiver->SetPoweredOn(!Receiver->IsPoweredOn());
		return;
	}
	if (!Handheld)
	{
		return;
	}
	if (!Handheld->IsPoweredOn() && !HasHandheldItem())
	{
		UBFMessageSubsystem::Post(this, LOCTEXT("NoRadio", "I don't have a radio."), 2.0f);
		return;
	}
	Handheld->SetPoweredOn(!Handheld->IsPoweredOn());
}

void UBFRadioOperatorComponent::Tune(float Steps)
{
	if (UBFRadioReceiverComponent* Receiver = GetActiveReceiver())
	{
		if (Receiver->IsPoweredOn())
		{
			Receiver->Tune(Steps);
		}
	}
}

void UBFRadioOperatorComponent::Respond()
{
	UBFRadioReceiverComponent* Receiver = GetActiveReceiver();
	UBFRadioSignalSubsystem* Signals = UBFRadioSignalSubsystem::Get(this);
	if (!Receiver || !Signals || !Receiver->GetReception().bCanRespond)
	{
		return;
	}
	FText Reply;
	if (Signals->Respond(Receiver->GetReception().SignalId, Reply))
	{
		// Transmitting is loud: whatever listens to the radio hears it too (Prompt 3).
		if (APawn* Pawn = Cast<APawn>(GetOwner()))
		{
			Pawn->MakeNoise(0.8f, Pawn, Pawn->GetActorLocation());
		}
		if (!Reply.IsEmpty())
		{
			UBFMessageSubsystem::Post(this, Reply, 5.0f);
		}
	}
}

void UBFRadioOperatorComponent::CyclePlayback()
{
	UBFRadioReceiverComponent* Receiver = ActiveStation ? ActiveStation->GetReceiver() : nullptr;
	UBFRadioSignalSubsystem* Signals = UBFRadioSignalSubsystem::Get(this);
	if (!Receiver || !Receiver->HasTapeDeck() || !Signals)
	{
		UBFMessageSubsystem::Post(this, LOCTEXT("NoDeck", "Recordings can only be played on the station's tape deck."), 2.5f);
		return;
	}
	const TArray<FName> Recordings = Signals->GetReplayableRecordings();
	if (Recordings.Num() == 0)
	{
		UBFMessageSubsystem::Post(this, LOCTEXT("NoTapes", "Nothing recorded yet."), 2.0f);
		return;
	}
	const int32 Current = Recordings.IndexOfByKey(Receiver->GetPlaybackSignal());
	if (Current == Recordings.Num() - 1)
	{
		Receiver->StopPlayback();
		return;
	}
	Receiver->StartPlayback(Recordings[Current + 1]); // INDEX_NONE + 1 = first
}

// --- Triangulation ------------------------------------------------------------------------------

void UBFRadioOperatorComponent::MarkBearing()
{
	UBFRadioReceiverComponent* Receiver = GetActiveReceiver();
	if (!Receiver || Receiver != Handheld)
	{
		UBFMessageSubsystem::Post(this, LOCTEXT("NeedHandheld", "Bearings need the handheld radio's antenna."), 2.5f);
		return;
	}
	const FBFRadioReception& Reception = Receiver->GetReception();
	if (!Reception.bLocked)
	{
		UBFMessageSubsystem::Post(this, LOCTEXT("TooWeak", "The signal is too weak to take a bearing."), 2.5f);
		return;
	}
	if (!Reception.bHasSource)
	{
		UBFMessageSubsystem::Post(this, LOCTEXT("Everywhere", "It's the same strength in every direction."), 2.5f);
		return;
	}

	FBFRadioBearing Bearing;
	Bearing.SignalId = Reception.SignalId;
	Bearing.Origin = Receiver->GetComponentLocation();
	Bearing.Direction = Receiver->GetForwardVector().GetSafeNormal2D();

	// Keep only the newest bearing per signal plus the new one.
	Bearings.RemoveAll([&Bearing](const FBFRadioBearing& Existing) { return Existing.SignalId != Bearing.SignalId; });
	if (Bearings.Num() == 0)
	{
		Bearings.Add(Bearing);
		UBFMessageSubsystem::Post(this, LOCTEXT("FirstBearing", "Bearing marked. Move somewhere else and take another."), 3.0f);
		return;
	}
	const FBFRadioBearing First = Bearings.Last();
	Bearings = {First, Bearing};
	Triangulate(First, Bearing);
}

void UBFRadioOperatorComponent::Triangulate(const FBFRadioBearing& First, const FBFRadioBearing& Second)
{
	using namespace BFLogic::Radio;
	const FVec2 P1{static_cast<float>(First.Origin.X), static_cast<float>(First.Origin.Y)};
	const FVec2 D1{static_cast<float>(First.Direction.X), static_cast<float>(First.Direction.Y)};
	const FVec2 P2{static_cast<float>(Second.Origin.X), static_cast<float>(Second.Origin.Y)};
	const FVec2 D2{static_cast<float>(Second.Direction.X), static_cast<float>(Second.Direction.Y)};
	FVec2 Estimate;
	if (!IntersectBearings(P1, D1, P2, D2, MinBearingAngle, Estimate))
	{
		Bearings = {Second}; // start again from the newest
		UBFMessageSubsystem::Post(this, LOCTEXT("NoFix", "The bearings don't cross. Take the second one from further to the side."), 3.5f);
		return;
	}

	UBFRadioSignalSubsystem* Signals = UBFRadioSignalSubsystem::Get(this);
	FVector Source;
	if (!Signals || !Signals->GetSourceLocation(First.SignalId, Source))
	{
		return;
	}
	const FVector EstimatedLocation(Estimate.X, Estimate.Y, Source.Z);

#if ENABLE_DRAW_DEBUG
	if (bDrawTriangulationDebug)
	{
		DrawDebugSphere(GetWorld(), EstimatedLocation, LocateTolerance, 16, FColor::Red, false, 15.0f);
		DrawDebugLine(GetWorld(), First.Origin, First.Origin + First.Direction * 5000.0f, FColor::Orange, false, 15.0f);
		DrawDebugLine(GetWorld(), Second.Origin, Second.Origin + Second.Direction * 5000.0f, FColor::Orange, false, 15.0f);
	}
#endif

	const float ErrorXY = static_cast<float>(FVector::Dist2D(EstimatedLocation, Source));
	const float DistanceMetres = static_cast<float>(FVector::Dist2D(Second.Origin, EstimatedLocation)) / 100.0f;
	const FText Direction = CompassDirection(Second.Origin, EstimatedLocation);
	if (ErrorXY <= LocateTolerance)
	{
		Signals->MarkLocated(First.SignalId, EstimatedLocation);
		UBFMessageSubsystem::Post(this, FText::Format(LOCTEXT("Located", "Source located: about {0} m {1}."), FText::AsNumber(FMath::RoundToInt(DistanceMetres)), Direction), 5.0f);
	}
	else
	{
		UBFMessageSubsystem::Post(this, FText::Format(LOCTEXT("Rough", "Rough fix: somewhere {0}, maybe {1} m. Point the antenna more carefully."), Direction, FText::AsNumber(FMath::RoundToInt(DistanceMetres))), 5.0f);
	}
	Bearings.Reset();
}

FText UBFRadioOperatorComponent::CompassDirection(const FVector& From, const FVector& To)
{
	// UE convention used by the level: +X = north, +Y = east.
	const FVector Delta = (To - From).GetSafeNormal2D();
	const float Degrees = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Delta.Y), static_cast<float>(Delta.X)));
	const int32 Sector = FMath::RoundToInt(FRotator::ClampAxis(Degrees) / 45.0f) % 8;
	static const FText Names[8] = {
		LOCTEXT("N", "north"), LOCTEXT("NE", "north-east"), LOCTEXT("E", "east"), LOCTEXT("SE", "south-east"),
		LOCTEXT("S", "south"), LOCTEXT("SW", "south-west"), LOCTEXT("W", "west"), LOCTEXT("NW", "north-west")};
	return Names[Sector];
}

// --- Items --------------------------------------------------------------------------------------

bool UBFRadioOperatorComponent::HandlesItem(const FBFItemData& Item) const
{
	return Item.UseType == EBFItemUse::ToggleRadio || Item.UseType == EBFItemUse::PlayRecording;
}

bool UBFRadioOperatorComponent::CanUseItem(const FBFItemData& Item, FText& OutReason) const
{
	if (Item.UseType == EBFItemUse::PlayRecording)
	{
		const UBFRadioReceiverComponent* Receiver = ActiveStation ? ActiveStation->GetReceiver() : nullptr;
		if (!Receiver || !Receiver->HasTapeDeck())
		{
			OutReason = LOCTEXT("NeedDeck", "I need a tape deck to play this.");
			return false;
		}
		return true;
	}
	return Handheld != nullptr;
}

bool UBFRadioOperatorComponent::UseItem(const FBFItemData& Item)
{
	if (Item.UseType == EBFItemUse::ToggleRadio)
	{
		TogglePower();
		return true;
	}
	UBFRadioReceiverComponent* Receiver = ActiveStation ? ActiveStation->GetReceiver() : nullptr;
	UBFRadioSignalSubsystem* Signals = UBFRadioSignalSubsystem::Get(this);
	if (!Receiver || !Signals || !Receiver->StartPlayback(Item.LinkedSignalId))
	{
		return false;
	}
	Signals->MarkDiscovered(Item.LinkedSignalId); // played once = in the log, replayable
	return true;
}

// --- Save ---------------------------------------------------------------------------------------

void UBFRadioOperatorComponent::WriteSaveData(UBFSaveGame& Save) const
{
	FBFRadioOperatorSaveData Data;
	Data.bHandheldOn = Handheld && Handheld->IsPoweredOn();
	Data.HandheldFrequency = Handheld ? Handheld->GetFrequency() : 100.0f;
	Save.WriteRecord(RecordKey, Data);
}

void UBFRadioOperatorComponent::ReadSaveData(const UBFSaveGame& Save)
{
	FBFRadioOperatorSaveData Data;
	if (!Save.ReadRecord(RecordKey, Data) || !Handheld)
	{
		return;
	}
	EndOperating();
	Bearings.Reset();
	Handheld->SetFrequency(Data.HandheldFrequency);
	Handheld->SetPoweredOn(Data.bHandheldOn && HasHandheldItem());
}

#undef LOCTEXT_NAMESPACE
