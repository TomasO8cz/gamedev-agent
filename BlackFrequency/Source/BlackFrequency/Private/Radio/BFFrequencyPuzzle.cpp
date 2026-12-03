#include "Radio/BFFrequencyPuzzle.h"

#include "BlackFrequency.h"
#include "Core/BFMessageSubsystem.h"
#include "Interaction/BFDoor.h"
#include "Kismet/GameplayStatics.h"
#include "Radio/BFRadio.h"
#include "Radio/BFRadioReceiverComponent.h"
#include "Story/BFStoryFlagSubsystem.h"

#define LOCTEXT_NAMESPACE "BFFrequencyPuzzle"

ABFFrequencyPuzzle::ABFFrequencyPuzzle()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ABFFrequencyPuzzle::BeginPlay()
{
	Super::BeginPlay();
	if (UBFStoryFlagSubsystem* Flags = UBFStoryFlagSubsystem::Get(this))
	{
		FlagsRestoredHandle = Flags->OnFlagsRestored.AddUObject(this, &ABFFrequencyPuzzle::SyncFromFlags);
	}
	if (!WatchedRadio)
	{
		UE_LOG(LogBlackFrequency, Warning, TEXT("%s has no WatchedRadio and can never be solved."), *GetName());
	}
	SyncFromFlags();
}

void ABFFrequencyPuzzle::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBFStoryFlagSubsystem* Flags = UBFStoryFlagSubsystem::Get(this))
	{
		Flags->OnFlagsRestored.Remove(FlagsRestoredHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void ABFFrequencyPuzzle::SyncFromFlags()
{
	const UBFStoryFlagSubsystem* Flags = UBFStoryFlagSubsystem::Get(this);
	const bool bSolved = Flags && !SolvedFlag.IsNone() && Flags->IsFlagSet(SolvedFlag);
	State = BFLogic::FFrequencyPuzzleState();
	State.bSolved = bSolved;
	ApplySolved(bSolved);
}

void ABFFrequencyPuzzle::ApplySolved(bool bSolved)
{
	for (ABFDoor* Door : DoorsToUnlock)
	{
		if (Door)
		{
			Door->SetLocked(!bSolved);
		}
	}
	SetActorTickEnabled(!bSolved);
}

void ABFFrequencyPuzzle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UBFRadioReceiverComponent* Receiver = WatchedRadio ? WatchedRadio->GetReceiver() : nullptr;
	if (!Receiver || TargetFrequencies.Num() == 0)
	{
		return;
	}

	const BFLogic::EPuzzleEvent Event = BFLogic::UpdateFrequencyPuzzle(State, TargetFrequencies.GetData(), TargetFrequencies.Num(),
		Receiver->GetFrequency(), Receiver->IsPoweredOn(), Tolerance, HoldSeconds, DeltaSeconds);

	switch (Event)
	{
	case BFLogic::EPuzzleEvent::StepCompleted:
		UGameplayStatics::PlaySoundAtLocation(this, StepSound, WatchedRadio->GetActorLocation());
		UBFMessageSubsystem::Post(this, LOCTEXT("Step", "A relay clicks somewhere in the wall."), 2.5f);
		break;
	case BFLogic::EPuzzleEvent::Reset:
		UBFMessageSubsystem::Post(this, LOCTEXT("Reset", "The relays clatter back. Wrong order."), 2.5f);
		break;
	case BFLogic::EPuzzleEvent::Solved:
		UGameplayStatics::PlaySoundAtLocation(this, SolvedSound, WatchedRadio->GetActorLocation());
		UBFMessageSubsystem::Post(this, LOCTEXT("Solved", "A heavy bolt slides open."), 3.0f);
		if (UBFStoryFlagSubsystem* Flags = UBFStoryFlagSubsystem::Get(this))
		{
			Flags->SetFlag(SolvedFlag, 1);
		}
		ApplySolved(true);
		break;
	default:
		break;
	}
}

#undef LOCTEXT_NAMESPACE
