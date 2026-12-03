// BLACK FREQUENCY - engine-independent movement math.
//
// Everything in Source/BlackFrequency/Public/Logic/ is plain C++17 with no Unreal includes so it
// can be compiled and unit-tested without the engine (see Tools/LogicTests). Unreal classes call
// into these functions; they never duplicate the rules.

#pragma once

#include <cmath>

namespace BFLogic
{
	inline constexpr float Pi = 3.14159265358979323846f;
	inline constexpr float TwoPi = 2.0f * Pi;

	/** Locomotion state used for speed, head bob, footstep cadence and noise. */
	enum class EGait : unsigned char
	{
		Idle,
		Walk,
		Sprint,
		Crouch
	};

	struct FGaitInput
	{
		/** Length of the 2D move input (0..1). */
		float InputMagnitude = 0.0f;
		/** Forward component of the move input (-1..1). Sprint needs forward intent. */
		float ForwardInput = 0.0f;
		bool bWantsSprint = false;
		bool bIsCrouched = false;
		bool bIsOnGround = true;
	};

	/** Input below this magnitude counts as no input (matches the stick dead zone). */
	inline constexpr float MoveInputThreshold = 0.1f;
	/** Forward input needed to sprint: no sprinting backwards or purely sideways. */
	inline constexpr float SprintForwardThreshold = 0.5f;

	inline EGait SelectGait(const FGaitInput& In)
	{
		if (In.bIsCrouched)
		{
			// Crouching always wins over sprint, even when idle, so crouch speed/noise apply.
			return In.InputMagnitude > MoveInputThreshold ? EGait::Crouch : EGait::Idle;
		}
		if (In.InputMagnitude <= MoveInputThreshold)
		{
			return EGait::Idle;
		}
		if (In.bWantsSprint && In.bIsOnGround && In.ForwardInput >= SprintForwardThreshold)
		{
			return EGait::Sprint;
		}
		return EGait::Walk;
	}

	struct FMovementSpeeds
	{
		float Walk = 250.0f;   // cm/s - deliberately slow, this is a horror game
		float Sprint = 430.0f; // cm/s
		float Crouch = 140.0f; // cm/s
	};

	/** Max ground speed for a gait. Idle returns the walk speed so acceleration feels the same. */
	inline float SpeedForGait(EGait Gait, const FMovementSpeeds& Speeds)
	{
		switch (Gait)
		{
		case EGait::Sprint: return Speeds.Sprint;
		case EGait::Crouch: return Speeds.Crouch;
		case EGait::Walk:
		case EGait::Idle:
		default:            return Speeds.Walk;
		}
	}

	// ---------------------------------------------------------------------------------------
	// Head bob and footstep cadence.
	//
	// One bob cycle (Phase 0 -> 1) is two steps. The head is lowest - and a foot lands - at
	// Phase 0.25 and 0.75. Vertical offset = cos(4*pi*Phase), lateral sway = sin(2*pi*Phase),
	// so the head sways towards the planted foot.
	// ---------------------------------------------------------------------------------------

	struct FHeadBobParams
	{
		float VerticalAmplitude = 1.4f; // cm at intensity 1 and walk speed
		float LateralAmplitude = 0.8f;  // cm at intensity 1 and walk speed
		float MaxSpeedScale = 1.4f;     // sprinting bobs more, but capped
	};

	struct FHeadBobOffset
	{
		float Vertical = 0.0f;
		float Lateral = 0.0f;
	};

	/** Distance in cm covered by one full bob cycle (two steps) for a gait. */
	inline float StrideCycleLength(EGait Gait)
	{
		switch (Gait)
		{
		case EGait::Sprint: return 210.0f;
		case EGait::Crouch: return 110.0f;
		case EGait::Walk:
		case EGait::Idle:
		default:            return 150.0f;
		}
	}

	/** Wraps any phase value into [0, 1). */
	inline float WrapPhase(float Phase)
	{
		float Wrapped = std::fmod(Phase, 1.0f);
		if (Wrapped < 0.0f)
		{
			Wrapped += 1.0f;
		}
		// fmod of a value just below an integer can round to exactly 1.0f.
		return Wrapped >= 1.0f ? 0.0f : Wrapped;
	}

	/**
	 * Advances the bob phase by the distance travelled this frame. Large frame spikes are
	 * clamped to half a cycle so a hitch can never skip a footstep entirely.
	 */
	inline float AdvancePhase(float Phase, float DistanceMoved, float CycleLength)
	{
		if (CycleLength <= 0.0f || DistanceMoved <= 0.0f)
		{
			return WrapPhase(Phase);
		}
		float Delta = DistanceMoved / CycleLength;
		if (Delta > 0.5f)
		{
			Delta = 0.5f;
		}
		return WrapPhase(Phase + Delta);
	}

	/** True if Marker lies in the half-open interval (From, To] walking forward with wrap. */
	inline bool PhaseCrossed(float From, float To, float Marker)
	{
		if (To >= From)
		{
			return Marker > From && Marker <= To;
		}
		// Wrapped past 1.0 -> 0.0.
		return Marker > From || Marker <= To;
	}

	/** Number of foot plants (Phase 0.25 and 0.75) between two consecutive phase samples. */
	inline int CountFootPlants(float OldPhase, float NewPhase)
	{
		if (OldPhase == NewPhase)
		{
			return 0;
		}
		return (PhaseCrossed(OldPhase, NewPhase, 0.25f) ? 1 : 0)
			+ (PhaseCrossed(OldPhase, NewPhase, 0.75f) ? 1 : 0);
	}

	/**
	 * Head bob offset for a phase.
	 * @param SpeedRatio  current ground speed / walk speed (0 when standing still).
	 * @param Intensity   user setting, 0 (off) .. 1 (full). Values outside are clamped.
	 */
	inline FHeadBobOffset ComputeHeadBob(float Phase, float SpeedRatio, float Intensity, const FHeadBobParams& Params)
	{
		const float ClampedIntensity = Intensity < 0.0f ? 0.0f : (Intensity > 1.0f ? 1.0f : Intensity);
		float SpeedScale = SpeedRatio < 0.0f ? 0.0f : SpeedRatio;
		if (SpeedScale > Params.MaxSpeedScale)
		{
			SpeedScale = Params.MaxSpeedScale;
		}
		const float Scale = ClampedIntensity * SpeedScale;

		FHeadBobOffset Out;
		Out.Vertical = std::cos(2.0f * TwoPi * Phase) * Params.VerticalAmplitude * Scale;
		Out.Lateral = std::sin(TwoPi * Phase) * Params.LateralAmplitude * Scale;
		return Out;
	}

	/** Relative loudness of one footstep, fed to AI hearing (0..1). */
	inline float FootstepLoudness(EGait Gait)
	{
		switch (Gait)
		{
		case EGait::Sprint: return 1.0f;
		case EGait::Walk:   return 0.45f;
		case EGait::Crouch: return 0.12f;
		case EGait::Idle:
		default:            return 0.0f;
		}
	}
}
