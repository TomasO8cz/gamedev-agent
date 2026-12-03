#include "Player/BFHeadBobComponent.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UBFHeadBobComponent::UBFHeadBobComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics; // after movement has been applied this frame
}

void UBFHeadBobComponent::SetIntensity(float NewIntensity)
{
	Intensity = FMath::Clamp(NewIntensity, 0.0f, 1.0f);
}

void UBFHeadBobComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement)
	{
		return;
	}

	const bool bGrounded = Movement->IsMovingOnGround();
	const float GroundSpeed = bGrounded ? static_cast<float>(Movement->Velocity.Size2D()) : 0.0f;
	const BFLogic::EGait LogicGait = ToLogicGait(Gait);

	FVector2D Target = FVector2D::ZeroVector;
	if (bGrounded && LogicGait != BFLogic::EGait::Idle && GroundSpeed > 1.0f)
	{
		const float OldPhase = Phase;
		Phase = BFLogic::AdvancePhase(Phase, GroundSpeed * DeltaTime, BFLogic::StrideCycleLength(LogicGait));

		const int32 Plants = BFLogic::CountFootPlants(OldPhase, Phase);
		for (int32 Index = 0; Index < Plants; ++Index)
		{
			OnFootPlant.Broadcast(Gait);
		}

		BFLogic::FHeadBobParams Params;
		Params.VerticalAmplitude = VerticalAmplitude;
		Params.LateralAmplitude = LateralAmplitude;
		const BFLogic::FHeadBobOffset Offset = BFLogic::ComputeHeadBob(Phase, GroundSpeed / ReferenceSpeed, Intensity, Params);
		Target = FVector2D(Offset.Lateral, Offset.Vertical);
	}

	// Smooth towards the target: no snapping when starting, stopping, or changing intensity.
	CurrentOffset = FMath::Vector2DInterpTo(CurrentOffset, Target, DeltaTime, SmoothingSpeed);
}
