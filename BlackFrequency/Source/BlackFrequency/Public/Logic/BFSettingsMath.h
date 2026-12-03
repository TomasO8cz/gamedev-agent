// BLACK FREQUENCY - engine-independent user setting ranges and menu navigation.
// See BFMovementMath.h for why this has no Unreal includes.

#pragma once

#include <cmath>

namespace BFLogic
{
	struct FSettingRange
	{
		float Min;
		float Max;
		float Default;
		float Step;

		float Clamp(float Value) const
		{
			if (!(Value == Value)) // NaN from a corrupted config file
			{
				return Default;
			}
			return Value < Min ? Min : (Value > Max ? Max : Value);
		}

		/**
		 * Moves Value by Direction steps, clamps, and snaps to the step grid so repeated
		 * presses never accumulate float drift (0.1 + 0.1 + ... != 1.0).
		 */
		float StepValue(float Value, int Direction) const
		{
			const float Raw = Clamp(Value) + static_cast<float>(Direction) * Step;
			const float Snapped = Min + std::round((Raw - Min) / Step) * Step;
			return Clamp(Snapped);
		}
	};

	namespace Settings
	{
		inline constexpr FSettingRange MouseSensitivity{0.1f, 5.0f, 1.0f, 0.05f};
		inline constexpr FSettingRange GamepadSensitivity{0.1f, 5.0f, 1.0f, 0.05f};
		/** 0 disables head bob completely (motion-sickness option). */
		inline constexpr FSettingRange HeadBobIntensity{0.0f, 1.0f, 0.5f, 0.1f};
		/** Horizontal field of view in degrees. */
		inline constexpr FSettingRange FieldOfView{70.0f, 110.0f, 90.0f, 1.0f};
	}

	/** Wraps a list index; Count <= 0 returns 0. Used by the pause and settings menus. */
	inline int WrapIndex(int Index, int Count)
	{
		if (Count <= 0)
		{
			return 0;
		}
		const int Mod = Index % Count;
		return Mod < 0 ? Mod + Count : Mod;
	}
}
