#include "Core/BFMessageSubsystem.h"

#include "BlackFrequency.h"
#include "Engine/World.h"

void UBFMessageSubsystem::PushMessage(const FText& Message, float DurationSeconds)
{
	UE_LOG(LogBlackFrequency, Verbose, TEXT("Message: %s"), *Message.ToString());
	OnMessagePosted.Broadcast(Message, FMath::Max(0.1f, DurationSeconds));
}

void UBFMessageSubsystem::Post(const UObject* WorldContext, const FText& Message, float DurationSeconds)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (UBFMessageSubsystem* Subsystem = World ? World->GetSubsystem<UBFMessageSubsystem>() : nullptr)
	{
		Subsystem->PushMessage(Message, DurationSeconds);
	}
}
