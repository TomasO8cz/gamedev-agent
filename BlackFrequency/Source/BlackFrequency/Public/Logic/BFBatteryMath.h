// BLACK FREQUENCY - engine-independent flashlight battery rules: drain, crank recharge,
// brightness levels and deterministic low-battery flicker. See BFMovementMath.h.

#pragma once

#include <cstdint>

namespace BFLogic
{
	namespace Battery
	{
		inline constexpr int BrightnessLevels = 3;
		/** Below this charge the light starts to flicker and the HUD warns. */
		inline constexpr float LowThreshold = 0.2f;

		inline float Clamp01(float V)
		{
			return V < 0.0f ? 0.0f : (V > 1.0f ? 1.0f : V);
		}

		inline int ClampLevel(int Level)
		{
			return Level < 0 ? 0 : (Level >= BrightnessLevels ? BrightnessLevels - 1 : Level);
		}

		/** Light output multiplier per brightness level (0 = dim, 2 = full). */
		inline float BrightnessScale(int Level)
		{
			switch (ClampLevel(Level))
			{
			case 0:  return 0.45f;
			case 1:  return 0.75f;
			default: return 1.0f;
			}
		}

		/**
		 * Charge lost per second. FullBrightnessLifetime is how long a full battery lasts at the
		 * highest level; dimmer levels last proportionally longer.
		 */
		inline float DrainPerSecond(int Level, float FullBrightnessLifetime)
		{
			if (FullBrightnessLifetime <= 0.0f)
			{
				return 0.0f;
			}
			return BrightnessScale(Level) / FullBrightnessLifetime;
		}

		/** Charge below this counts as empty (float drain over many frames never lands on exactly 0). */
		inline constexpr float EmptyEpsilon = 1e-4f;

		inline float ApplyDrain(float Charge, float RatePerSecond, float DeltaSeconds)
		{
			const float Loss = RatePerSecond > 0.0f && DeltaSeconds > 0.0f ? RatePerSecond * DeltaSeconds : 0.0f;
			const float Result = Clamp01(Charge - Loss);
			return Result < EmptyEpsilon ? 0.0f : Result;
		}

		inline float AddCharge(float Charge, float Amount)
		{
			return Clamp01(Charge + (Amount > 0.0f ? Amount : 0.0f));
		}

		inline bool IsLow(float Charge)
		{
			return Charge < LowThreshold;
		}

		/** Small deterministic integer hash (so flicker is reproducible in tests and replays). */
		inline std::uint32_t Hash(std::uint32_t X)
		{
			X ^= X >> 16;
			X *= 0x7feb352dU;
			X ^= X >> 15;
			X *= 0x846ca68bU;
			X ^= X >> 16;
			return X;
		}

		/** Uniform 0..1 from a hash. */
		inline float HashToUnit(std::uint32_t X)
		{
			return static_cast<float>(Hash(X) & 0xFFFFFFU) / static_cast<float>(0xFFFFFFU);
		}

		/** Flicker updates in buckets of this many seconds. */
		inline constexpr float FlickerBucketSeconds = 0.07f;

		/**
		 * Light multiplier caused by a weak battery. 1 above LowThreshold, 0 when empty. In
		 * between, each 70 ms bucket may dip; dips get more frequent as the charge falls.
		 */
		inline float FlickerMultiplier(float Charge, float TimeSeconds, std::uint32_t Seed)
		{
			if (Charge <= 0.0f)
			{
				return 0.0f;
			}
			if (Charge >= LowThreshold)
			{
				return 1.0f;
			}
			const float Weakness = 1.0f - Charge / LowThreshold; // 0..1
			const std::uint32_t Bucket = static_cast<std::uint32_t>(TimeSeconds > 0.0f ? TimeSeconds / FlickerBucketSeconds : 0.0f);
			const float Roll = HashToUnit(Bucket * 2654435761U ^ Seed);
			const float DipChance = 0.08f + 0.55f * Weakness;
			if (Roll >= DipChance)
			{
				return 1.0f - 0.25f * Weakness; // steady but slowly dimming
			}
			const float Depth = HashToUnit(Bucket ^ (Seed * 40503U));
			return 0.05f + 0.45f * Depth; // a visible dip
		}

		/** Final light intensity multiplier (0..1) for the current state. */
		inline float LightOutput(float Charge, int Level, float TimeSeconds, std::uint32_t Seed)
		{
			return BrightnessScale(Level) * FlickerMultiplier(Charge, TimeSeconds, Seed);
		}
	}
}
