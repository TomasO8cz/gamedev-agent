#include "Player/BFFootstepComponent.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Logic/BFMovementMath.h"

void UBFFootstepComponent::HandleFootPlant(EBFMovementGait Gait)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)
	{
		return;
	}

	const float Loudness = BFLogic::FootstepLoudness(ToLogicGait(Gait));
	if (Loudness <= 0.0f)
	{
		return;
	}

	const float HalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector FootLocation = Character->GetActorLocation() - FVector(0.0f, 0.0f, HalfHeight);

	USoundBase* Sound = nullptr;
	switch (Gait)
	{
	case EBFMovementGait::Sprint: Sound = RunSound; break;
	case EBFMovementGait::Crouch: Sound = CrouchSound; break;
	default:                      Sound = WalkSound; break;
	}
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, FootLocation);
	}

	// Feeds AI Perception hearing once the EnemyAI module exists (Prompt 3).
	Character->MakeNoise(Loudness, Character, FootLocation, NoiseRange * Loudness, NoiseTag);
	OnFootstep.Broadcast(Gait, Loudness);
}
