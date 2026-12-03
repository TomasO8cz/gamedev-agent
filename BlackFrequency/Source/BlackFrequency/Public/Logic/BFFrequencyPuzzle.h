// BLACK FREQUENCY - engine-independent frequency puzzle: hold a sequence of frequencies in order.
// See BFMovementMath.h for why this has no Unreal includes.

#pragma once

#include <cmath>

namespace BFLogic
{
	struct FFrequencyPuzzleState
	{
		int StepIndex = 0;
		float HoldTime = 0.0f;
		/** Time spent deliberately holding a target that is not the current step. */
		float WrongHoldTime = 0.0f;
		bool bSolved = false;
	};

	enum class EPuzzleEvent : unsigned char
	{
		None,
		StepCompleted,
		Solved,
		Reset
	};

	/**
	 * Advances the puzzle by DeltaSeconds.
	 * - Holding the current target within Tolerance for HoldSeconds completes the step.
	 * - Sweeping across other targets is harmless (the dial has to pass through them), but
	 *   *holding* a wrong target for HoldSeconds resets the sequence.
	 * - Turning the receiver off pauses the hold timers without losing progress.
	 */
	inline EPuzzleEvent UpdateFrequencyPuzzle(FFrequencyPuzzleState& State, const float* Targets, int TargetCount,
		float Tuned, bool bReceiverOn, float Tolerance, float HoldSeconds, float DeltaSeconds)
	{
		if (State.bSolved || Targets == nullptr || TargetCount <= 0)
		{
			return EPuzzleEvent::None;
		}
		if (!bReceiverOn)
		{
			State.HoldTime = 0.0f;
			State.WrongHoldTime = 0.0f;
			return EPuzzleEvent::None;
		}

		if (std::fabs(Tuned - Targets[State.StepIndex]) <= Tolerance)
		{
			State.WrongHoldTime = 0.0f;
			State.HoldTime += DeltaSeconds;
			if (State.HoldTime < HoldSeconds)
			{
				return EPuzzleEvent::None;
			}
			State.HoldTime = 0.0f;
			++State.StepIndex;
			if (State.StepIndex >= TargetCount)
			{
				State.bSolved = true;
				return EPuzzleEvent::Solved;
			}
			return EPuzzleEvent::StepCompleted;
		}

		State.HoldTime = 0.0f;
		bool bOnWrongTarget = false;
		for (int Index = 0; Index < TargetCount; ++Index)
		{
			// The previous step's frequency is where the player naturally is right after completing it.
			if (Index != State.StepIndex && Index != State.StepIndex - 1 && std::fabs(Tuned - Targets[Index]) <= Tolerance)
			{
				bOnWrongTarget = true;
				break;
			}
		}
		if (!bOnWrongTarget)
		{
			State.WrongHoldTime = 0.0f;
			return EPuzzleEvent::None;
		}

		State.WrongHoldTime += DeltaSeconds;
		if (State.WrongHoldTime >= HoldSeconds && State.StepIndex > 0)
		{
			State.StepIndex = 0;
			State.WrongHoldTime = 0.0f;
			return EPuzzleEvent::Reset;
		}
		return EPuzzleEvent::None;
	}
}
