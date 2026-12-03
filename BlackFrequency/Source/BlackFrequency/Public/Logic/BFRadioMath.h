// BLACK FREQUENCY - engine-independent radio reception rules (tuning, attenuation, direction,
// interference, static, triangulation). See BFMovementMath.h for why this has no Unreal includes.

#pragma once

#include <cmath>

namespace BFLogic
{
	namespace Radio
	{
		struct FBand
		{
			float Min = 87.5f;  // MHz
			float Max = 108.0f; // MHz
			float Step = 0.05f; // MHz, smallest tuning increment
		};

		/** Reception at or above this effective strength counts as "locked" (clear, subtitled). */
		inline constexpr float LockThreshold = 0.55f;
		/** Seconds a signal must stay locked before it counts as discovered. */
		inline constexpr float DiscoveryHoldSeconds = 1.5f;
		/** Static never fully disappears on an analog set. */
		inline constexpr float StaticFloor = 0.06f;

		inline float Clamp01(float V)
		{
			return V < 0.0f ? 0.0f : (V > 1.0f ? 1.0f : V);
		}

		inline float ClampFrequency(float Frequency, const FBand& Band)
		{
			if (!(Frequency == Frequency))
			{
				return Band.Min;
			}
			return Frequency < Band.Min ? Band.Min : (Frequency > Band.Max ? Band.Max : Frequency);
		}

		/** Snaps to the band's step grid (measured from Min) and clamps. */
		inline float SnapFrequency(float Frequency, const FBand& Band)
		{
			const float Clamped = ClampFrequency(Frequency, Band);
			if (Band.Step <= 0.0f)
			{
				return Clamped;
			}
			const float Snapped = Band.Min + std::round((Clamped - Band.Min) / Band.Step) * Band.Step;
			return ClampFrequency(Snapped, Band);
		}

		/**
		 * How well the dial is tuned to a signal: 1 exactly on it, cos^2 falloff to 0 at
		 * HalfBandwidth away. A wider signal is easier to find but bleeds into neighbours.
		 */
		inline float TuningResponse(float Tuned, float SignalFrequency, float HalfBandwidth)
		{
			if (HalfBandwidth <= 0.0f)
			{
				return std::fabs(Tuned - SignalFrequency) < 1e-4f ? 1.0f : 0.0f;
			}
			const float Offset = std::fabs(Tuned - SignalFrequency) / HalfBandwidth;
			if (Offset >= 1.0f)
			{
				return 0.0f;
			}
			const float C = std::cos(Offset * 1.57079632679f);
			return C * C;
		}

		/**
		 * Distance falloff. Range <= 0 means a broadcast that is heard everywhere. Full strength
		 * inside 20 % of the range, then a smoothstep down to 0 at the range.
		 */
		inline float DistanceFactor(float Distance, float Range)
		{
			if (Range <= 0.0f)
			{
				return 1.0f;
			}
			const float Inner = Range * 0.2f;
			if (Distance <= Inner)
			{
				return 1.0f;
			}
			if (Distance >= Range)
			{
				return 0.0f;
			}
			const float T = 1.0f - (Distance - Inner) / (Range - Inner);
			return T * T * (3.0f - 2.0f * T);
		}

		/**
		 * Antenna directivity used for triangulation. CosAngle = cos(angle between the antenna's
		 * facing and the direction to the source). Directivity 0 = omnidirectional, 1 = only
		 * hears what it points at. Facing the source always gives 1.
		 */
		inline float DirectionalGain(float CosAngle, float Directivity)
		{
			const float D = Clamp01(Directivity);
			const float Facing = CosAngle > 0.0f ? CosAngle : 0.0f;
			return (1.0f - D) + D * Facing * Facing;
		}

		/** Raw reception of one signal before interference. Result 0..1. */
		inline float ReceptionStrength(float BaseStrength, float Tuning, float Distance, float Directional, float Sensitivity)
		{
			return Clamp01(BaseStrength * Tuning * Distance * Directional * Sensitivity);
		}

		/** Interference contributed by one emitter (e.g. THE LISTENER, a generator) at a distance. */
		inline float InterferenceAt(float Distance, float Radius, float Strength)
		{
			if (Radius <= 0.0f || Distance >= Radius)
			{
				return 0.0f;
			}
			const float T = 1.0f - Distance / Radius;
			return Clamp01(Strength * T * T);
		}

		/** Several emitters combine like probabilities: 1 - prod(1 - i). */
		inline float CombineInterference(float A, float B)
		{
			return 1.0f - (1.0f - Clamp01(A)) * (1.0f - Clamp01(B));
		}

		/** Interference drowns the signal. */
		inline float EffectiveStrength(float Strength, float Interference)
		{
			return Clamp01(Strength * (1.0f - 0.7f * Clamp01(Interference)));
		}

		/** Static volume: loud when nothing is received, pushed up by interference, never zero. */
		inline float StaticLevel(float BestEffectiveStrength, float Interference)
		{
			const float Base = StaticFloor + (1.0f - Clamp01(BestEffectiveStrength)) * (1.0f - StaticFloor);
			return Clamp01(Base + 0.6f * Clamp01(Interference));
		}

		inline bool IsLocked(float EffectiveStrength)
		{
			return EffectiveStrength >= LockThreshold;
		}

		/**
		 * Fraction of a transmission's characters that are intelligible at a given strength.
		 * Below 0.15 nothing; at the lock threshold and above everything.
		 */
		inline float Intelligibility(float EffectiveStrength)
		{
			const float Low = 0.15f;
			if (EffectiveStrength <= Low)
			{
				return 0.0f;
			}
			if (EffectiveStrength >= LockThreshold)
			{
				return 1.0f;
			}
			return (EffectiveStrength - Low) / (LockThreshold - Low);
		}

		// --- Triangulation ----------------------------------------------------------------------

		struct FVec2
		{
			float X = 0.0f;
			float Y = 0.0f;
		};

		inline float Cross(const FVec2& A, const FVec2& B)
		{
			return A.X * B.Y - A.Y * B.X;
		}

		inline float Length(const FVec2& V)
		{
			return std::sqrt(V.X * V.X + V.Y * V.Y);
		}

		/** Angle in degrees (0..180) between two directions; 0 if either is degenerate. */
		inline float AngleBetweenDeg(const FVec2& A, const FVec2& B)
		{
			const float LA = Length(A);
			const float LB = Length(B);
			if (LA <= 1e-6f || LB <= 1e-6f)
			{
				return 0.0f;
			}
			float Cos = (A.X * B.X + A.Y * B.Y) / (LA * LB);
			Cos = Cos < -1.0f ? -1.0f : (Cos > 1.0f ? 1.0f : Cos);
			return std::acos(Cos) * 57.2957795131f;
		}

		/**
		 * Intersects two bearings (rays from P1 along D1 and from P2 along D2) in the ground plane.
		 * Fails when the bearings are closer than MinAngleDeg to parallel (too little information)
		 * or when they only meet behind one of the observers.
		 */
		inline bool IntersectBearings(const FVec2& P1, const FVec2& D1, const FVec2& P2, const FVec2& D2, float MinAngleDeg, FVec2& Out)
		{
			const float Angle = AngleBetweenDeg(D1, D2);
			if (Angle < MinAngleDeg || Angle > 180.0f - MinAngleDeg)
			{
				return false;
			}
			const float Denominator = Cross(D1, D2);
			if (std::fabs(Denominator) <= 1e-6f)
			{
				return false;
			}
			const FVec2 Delta{P2.X - P1.X, P2.Y - P1.Y};
			const float T1 = Cross(Delta, D2) / Denominator;
			const float T2 = Cross(Delta, D1) / Denominator;
			if (T1 < 0.0f || T2 < 0.0f)
			{
				return false;
			}
			Out = FVec2{P1.X + D1.X * T1, P1.Y + D1.Y * T1};
			return true;
		}
	}
}
