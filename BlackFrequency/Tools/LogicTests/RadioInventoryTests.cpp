// Engine-independent unit tests for the Prompt 2 rules: radio reception and triangulation,
// frequency puzzles, flashlight battery, inventory capacity and story-flag conditions.

#include "Logic/BFBatteryMath.h"
#include "Logic/BFFrequencyPuzzle.h"
#include "Logic/BFInventoryRules.h"
#include "Logic/BFRadioMath.h"

#include "TestHarness.h"

using BFTest::Near;
using namespace BFLogic;

// --- Frequency tuning -------------------------------------------------------------------------

TEST(Radio_FrequencyClampAndSnap)
{
	const Radio::FBand Band;
	CHECK(Radio::ClampFrequency(50.0f, Band) == Band.Min);
	CHECK(Radio::ClampFrequency(200.0f, Band) == Band.Max);
	CHECK(Radio::ClampFrequency(std::nanf(""), Band) == Band.Min);
	CHECK(Near(Radio::SnapFrequency(91.72f, Band), 91.70f, 1e-3f));
	CHECK(Near(Radio::SnapFrequency(91.73f, Band), 91.75f, 1e-3f));
	CHECK(Radio::SnapFrequency(500.0f, Band) == Band.Max);

	// 400 single steps up from the bottom land exactly on 107.5 MHz, no float drift.
	float F = Band.Min;
	for (int i = 0; i < 400; ++i)
	{
		F = Radio::SnapFrequency(F + Band.Step, Band);
	}
	CHECK(Near(F, 107.5f, 1e-3f));
}

TEST(Radio_TuningResponsePeaksOnSignal)
{
	CHECK(Near(Radio::TuningResponse(94.1f, 94.1f, 0.3f), 1.0f));
	const float Half = Radio::TuningResponse(94.25f, 94.1f, 0.3f);
	CHECK(Half > 0.4f && Half < 0.6f);
	CHECK(Radio::TuningResponse(94.45f, 94.1f, 0.3f) == 0.0f);
	CHECK(Near(Radio::TuningResponse(93.8f, 94.1f, 0.3f), 0.0f)); // edge: float rounding may leave ~1e-9
	// Symmetric
	CHECK(Near(Radio::TuningResponse(94.0f, 94.1f, 0.3f), Radio::TuningResponse(94.2f, 94.1f, 0.3f)));
	// Degenerate bandwidth: exact match only
	CHECK(Radio::TuningResponse(94.1f, 94.1f, 0.0f) == 1.0f);
	CHECK(Radio::TuningResponse(94.11f, 94.1f, 0.0f) == 0.0f);
}

TEST(Radio_DistanceFalloff)
{
	CHECK(Radio::DistanceFactor(100000.0f, 0.0f) == 1.0f); // broadcast: everywhere
	CHECK(Radio::DistanceFactor(100.0f, 2000.0f) == 1.0f); // inner 20 %
	CHECK(Radio::DistanceFactor(2000.0f, 2000.0f) == 0.0f);
	const float Near1 = Radio::DistanceFactor(800.0f, 2000.0f);
	const float Far1 = Radio::DistanceFactor(1500.0f, 2000.0f);
	CHECK(Near1 > Far1 && Far1 > 0.0f && Near1 < 1.0f); // walking towards a source raises strength
}

TEST(Radio_DirectionalGain)
{
	CHECK(Radio::DirectionalGain(1.0f, 0.8f) == 1.0f);         // facing the source
	CHECK(Near(Radio::DirectionalGain(-1.0f, 0.8f), 0.2f));    // back turned
	CHECK(Radio::DirectionalGain(-1.0f, 0.0f) == 1.0f);        // omnidirectional
	CHECK(Radio::DirectionalGain(0.7f, 0.8f) > Radio::DirectionalGain(0.2f, 0.8f));
}

TEST(Radio_InterferenceDrownsSignal)
{
	CHECK(Radio::InterferenceAt(600.0f, 500.0f, 1.0f) == 0.0f);
	CHECK(Near(Radio::InterferenceAt(0.0f, 500.0f, 0.8f), 0.8f));
	CHECK(Radio::InterferenceAt(100.0f, 500.0f, 1.0f) > Radio::InterferenceAt(300.0f, 500.0f, 1.0f));
	CHECK(Near(Radio::CombineInterference(0.5f, 0.5f), 0.75f));
	CHECK(Radio::CombineInterference(0.0f, 0.0f) == 0.0f);

	const float Clean = Radio::EffectiveStrength(0.9f, 0.0f);
	const float Noisy = Radio::EffectiveStrength(0.9f, 1.0f);
	CHECK(Radio::IsLocked(Clean));
	CHECK(!Radio::IsLocked(Noisy)); // THE LISTENER nearby can break a lock
}

TEST(Radio_StaticLevel)
{
	CHECK(Near(Radio::StaticLevel(0.0f, 0.0f), 1.0f));
	CHECK(Near(Radio::StaticLevel(1.0f, 0.0f), Radio::StaticFloor)); // never silent
	CHECK(Radio::StaticLevel(1.0f, 0.5f) > Radio::StaticLevel(1.0f, 0.0f));
	CHECK(Radio::StaticLevel(0.5f, 1.0f) <= 1.0f);
}

TEST(Radio_ReceptionAndIntelligibility)
{
	CHECK(Radio::ReceptionStrength(1.0f, 1.0f, 1.0f, 1.0f, 1.5f) == 1.0f); // clamped
	CHECK(Near(Radio::ReceptionStrength(0.8f, 0.5f, 1.0f, 1.0f, 1.0f), 0.4f));
	CHECK(Radio::Intelligibility(0.1f) == 0.0f);
	CHECK(Radio::Intelligibility(Radio::LockThreshold) == 1.0f);
	const float Mid = Radio::Intelligibility(0.35f);
	CHECK(Mid > 0.0f && Mid < 1.0f);
}

TEST(Radio_TriangulationFindsSource)
{
	const Radio::FVec2 Source{500.0f, 300.0f};
	const Radio::FVec2 P1{0.0f, 0.0f};
	const Radio::FVec2 P2{800.0f, -200.0f};
	const Radio::FVec2 D1{Source.X - P1.X, Source.Y - P1.Y};
	const Radio::FVec2 D2{Source.X - P2.X, Source.Y - P2.Y};
	Radio::FVec2 Out;
	CHECK(Radio::IntersectBearings(P1, D1, P2, D2, 15.0f, Out));
	CHECK(Near(Out.X, Source.X, 0.1f) && Near(Out.Y, Source.Y, 0.1f));
}

TEST(Radio_TriangulationRejectsBadBearings)
{
	Radio::FVec2 Out;
	// Parallel bearings
	CHECK(!Radio::IntersectBearings({0, 0}, {1, 0}, {0, 100}, {1, 0}, 15.0f, Out));
	// Nearly parallel (5 degrees) is not enough information
	CHECK(!Radio::IntersectBearings({0, 0}, {1, 0}, {0, 100}, {1.0f, -0.0875f}, 15.0f, Out));
	// Lines meet only behind the observers
	CHECK(!Radio::IntersectBearings({0, 0}, {-1, -1}, {100, 0}, {1, -1}, 15.0f, Out));
	CHECK(Near(Radio::AngleBetweenDeg({1, 0}, {0, 1}), 90.0f, 1e-3f));
	CHECK(Radio::AngleBetweenDeg({0, 0}, {0, 1}) == 0.0f);
}

// --- Frequency puzzle -------------------------------------------------------------------------

namespace
{
	const float PuzzleTargets[3] = {98.0f, 103.5f, 88.1f};

	EPuzzleEvent Hold(FFrequencyPuzzleState& S, float Freq, float Seconds, bool bOn = true)
	{
		EPuzzleEvent Last = EPuzzleEvent::None;
		for (float T = 0.0f; T < Seconds - 1e-4f; T += 0.1f)
		{
			const EPuzzleEvent E = UpdateFrequencyPuzzle(S, PuzzleTargets, 3, Freq, bOn, 0.1f, 2.0f, 0.1f);
			if (E != EPuzzleEvent::None)
			{
				Last = E;
			}
		}
		return Last;
	}
}

TEST(Puzzle_SolvedInOrder)
{
	FFrequencyPuzzleState S;
	CHECK(Hold(S, 98.0f, 2.1f) == EPuzzleEvent::StepCompleted);
	CHECK(S.StepIndex == 1);
	CHECK(Hold(S, 103.45f, 2.1f) == EPuzzleEvent::StepCompleted); // within tolerance
	CHECK(Hold(S, 88.1f, 2.1f) == EPuzzleEvent::Solved);
	CHECK(S.bSolved);
	CHECK(Hold(S, 98.0f, 3.0f) == EPuzzleEvent::None); // stays solved
}

TEST(Puzzle_ShortHoldDoesNotCount)
{
	FFrequencyPuzzleState S;
	CHECK(Hold(S, 98.0f, 1.0f) == EPuzzleEvent::None);
	Hold(S, 95.0f, 0.2f); // tune away: hold timer resets
	CHECK(Hold(S, 98.0f, 1.5f) == EPuzzleEvent::None);
	CHECK(S.StepIndex == 0);
}

TEST(Puzzle_SweepingThroughIsHarmlessButHoldingWrongResets)
{
	FFrequencyPuzzleState S;
	Hold(S, 98.0f, 2.1f);
	CHECK(S.StepIndex == 1);
	Hold(S, 88.1f, 0.5f); // pass over a later target briefly
	CHECK(S.StepIndex == 1);
	CHECK(Hold(S, 88.1f, 2.1f) == EPuzzleEvent::Reset); // deliberately hold it
	CHECK(S.StepIndex == 0);
}

TEST(Puzzle_PowerOffPausesWithoutLosingProgress)
{
	FFrequencyPuzzleState S;
	Hold(S, 98.0f, 2.1f);
	Hold(S, 103.5f, 1.5f);
	Hold(S, 103.5f, 5.0f, false); // radio off
	CHECK(S.StepIndex == 1);
	CHECK(S.HoldTime == 0.0f);
	CHECK(UpdateFrequencyPuzzle(S, nullptr, 0, 98.0f, true, 0.1f, 2.0f, 0.1f) == EPuzzleEvent::None);
}

// --- Battery / flashlight -----------------------------------------------------------------------

TEST(Battery_DrainScalesWithBrightness)
{
	const float Lifetime = 300.0f;
	CHECK(Near(Battery::DrainPerSecond(2, Lifetime), 1.0f / 300.0f));
	CHECK(Battery::DrainPerSecond(0, Lifetime) < Battery::DrainPerSecond(1, Lifetime));
	CHECK(Battery::DrainPerSecond(1, 0.0f) == 0.0f);

	float Charge = 1.0f;
	for (int i = 0; i < 300 * 10; ++i)
	{
		Charge = Battery::ApplyDrain(Charge, Battery::DrainPerSecond(2, Lifetime), 0.1f);
	}
	CHECK(Charge == 0.0f); // fully drained after its lifetime, never negative
}

TEST(Battery_ChargeAndReplace)
{
	CHECK(Near(Battery::AddCharge(0.5f, 0.2f), 0.7f));
	CHECK(Battery::AddCharge(0.9f, 0.5f) == 1.0f);
	CHECK(Battery::AddCharge(0.5f, -1.0f) == 0.5f);
	CHECK(Battery::ApplyDrain(0.5f, -1.0f, 1.0f) == 0.5f);
	CHECK(Battery::IsLow(0.1f) && !Battery::IsLow(0.5f));
	CHECK(Battery::ClampLevel(7) == Battery::BrightnessLevels - 1 && Battery::ClampLevel(-2) == 0);
}

TEST(Battery_FlickerOnlyWhenLow)
{
	for (float T = 0.0f; T < 5.0f; T += 0.05f)
	{
		CHECK(Battery::FlickerMultiplier(0.8f, T, 7u) == 1.0f);
	}
	CHECK(Battery::FlickerMultiplier(0.0f, 1.0f, 7u) == 0.0f);
}

TEST(Battery_FlickerIsDeterministicAndWorsensWithCharge)
{
	CHECK(Battery::FlickerMultiplier(0.1f, 1.234f, 3u) == Battery::FlickerMultiplier(0.1f, 1.234f, 3u));

	auto CountDips = [](float Charge) {
		int Dips = 0;
		for (int Bucket = 0; Bucket < 2000; ++Bucket)
		{
			const float T = (static_cast<float>(Bucket) + 0.5f) * Battery::FlickerBucketSeconds;
			if (Battery::FlickerMultiplier(Charge, T, 11u) < 0.55f)
			{
				++Dips;
			}
		}
		return Dips;
	};
	const int SlightlyLow = CountDips(0.18f);
	const int NearlyEmpty = CountDips(0.02f);
	CHECK(SlightlyLow > 0);
	CHECK(NearlyEmpty > SlightlyLow * 2);
	for (float T = 0.0f; T < 3.0f; T += 0.03f)
	{
		const float M = Battery::FlickerMultiplier(0.05f, T, 1u);
		CHECK(M >= 0.0f && M <= 1.0f);
	}
}

// --- Inventory capacity / conditions ----------------------------------------------------------

TEST(Inventory_RoomForItem)
{
	const int Stacks[2] = {4, 1};
	CHECK(RoomForItem(4, Stacks, 2, 0) == 3);
	CHECK(RoomForItem(4, Stacks, 2, 2) == 11);
	CHECK(RoomForItem(1, nullptr, 0, 3) == 3);
	CHECK(RoomForItem(0, nullptr, 0, 3) == 3); // bad MaxStack treated as 1
	CHECK(RoomForItem(4, nullptr, 0, -2) == 0);
	const int Overfull[1] = {9};
	CHECK(RoomForItem(4, Overfull, 1, 0) == 0); // corrupted save cannot create negative room
}

TEST(Inventory_KeyItemsNeverUseCapacity)
{
	CHECK(!UsesCapacity(true));
	CHECK(UsesCapacity(false));
}

TEST(Flags_Compare)
{
	CHECK(Compare(1, ECompare::Equal, 1));
	CHECK(Compare(0, ECompare::NotEqual, 1));
	CHECK(Compare(2, ECompare::Greater, 1) && !Compare(1, ECompare::Greater, 1));
	CHECK(Compare(1, ECompare::GreaterOrEqual, 1));
	CHECK(Compare(0, ECompare::Less, 1) && Compare(1, ECompare::LessOrEqual, 1));
}
