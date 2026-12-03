// BLACK FREQUENCY - engine-independent door rules. See BFMovementMath.h for why this has no
// Unreal includes.

#pragma once

#include <cmath>

namespace BFLogic
{
	/** Moves Current towards Target by at most MaxDelta (MaxDelta >= 0). */
	inline float StepTowards(float Current, float Target, float MaxDelta)
	{
		if (MaxDelta <= 0.0f)
		{
			return Current;
		}
		const float Diff = Target - Current;
		if (std::fabs(Diff) <= MaxDelta)
		{
			return Target;
		}
		return Current + (Diff > 0.0f ? MaxDelta : -MaxDelta);
	}

	/**
	 * Which way a hinged door swings so it opens AWAY from whoever opens it.
	 *
	 * Doors are modelled with the leaf along local +X from the hinge, so a positive yaw swings
	 * the leaf towards local +Y. SideDot is dot(door local +Y in world space, direction from the
	 * hinge to the opener). Opener on the +Y side (SideDot >= 0) -> swing towards -Y -> -1.
	 */
	inline float ChooseSwingSign(float SideDot)
	{
		return SideDot >= 0.0f ? -1.0f : 1.0f;
	}

	/** Door angle is considered closed within this tolerance (degrees). */
	inline constexpr float DoorClosedTolerance = 0.5f;

	inline bool IsDoorClosed(float AngleDegrees)
	{
		return std::fabs(AngleDegrees) <= DoorClosedTolerance;
	}
}
