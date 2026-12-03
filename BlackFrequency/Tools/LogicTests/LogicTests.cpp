// Engine-independent unit tests for Source/BlackFrequency/Public/Logic/*.h.
// Build and run: see Tools/LogicTests/README.md. Exit code 0 = all tests passed.

#include "Logic/BFDoorMath.h"
#include "Logic/BFMovementMath.h"
#include "Logic/BFSettingsMath.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace
{
	int GFailures = 0;
	int GChecks = 0;

	void Check(bool bCondition, const char* Expr, const char* File, int Line)
	{
		++GChecks;
		if (!bCondition)
		{
			++GFailures;
			std::printf("    FAILED: %s (%s:%d)\n", Expr, File, Line);
		}
	}

	bool Near(float A, float B, float Tolerance = 1e-4f)
	{
		return std::fabs(A - B) <= Tolerance;
	}

	struct FTestCase
	{
		std::string Name;
		std::function<void()> Body;
	};

	std::vector<FTestCase>& Registry()
	{
		static std::vector<FTestCase> Tests;
		return Tests;
	}

	struct FRegistrar
	{
		FRegistrar(const char* Name, std::function<void()> Body) { Registry().push_back({Name, std::move(Body)}); }
	};
}

#define CHECK(Expr) Check((Expr), #Expr, __FILE__, __LINE__)
#define TEST(Name) \
	static void Name(); \
	static FRegistrar Name##_Registrar(#Name, Name); \
	static void Name()

using namespace BFLogic;

// --- Gait -----------------------------------------------------------------------------------

TEST(Gait_NoInputIsIdle)
{
	FGaitInput In;
	CHECK(SelectGait(In) == EGait::Idle);
	In.InputMagnitude = MoveInputThreshold; // exactly at the dead zone still counts as idle
	CHECK(SelectGait(In) == EGait::Idle);
}

TEST(Gait_ForwardInputWalks)
{
	FGaitInput In;
	In.InputMagnitude = 1.0f;
	In.ForwardInput = 1.0f;
	CHECK(SelectGait(In) == EGait::Walk);
}

TEST(Gait_SprintNeedsForwardIntentAndGround)
{
	FGaitInput In;
	In.InputMagnitude = 1.0f;
	In.bWantsSprint = true;

	In.ForwardInput = 1.0f;
	CHECK(SelectGait(In) == EGait::Sprint);

	In.ForwardInput = -1.0f; // backwards
	CHECK(SelectGait(In) == EGait::Walk);

	In.ForwardInput = 0.0f; // pure strafe
	CHECK(SelectGait(In) == EGait::Walk);

	In.ForwardInput = 1.0f;
	In.bIsOnGround = false; // falling
	CHECK(SelectGait(In) == EGait::Walk);
}

TEST(Gait_CrouchOverridesSprint)
{
	FGaitInput In;
	In.InputMagnitude = 1.0f;
	In.ForwardInput = 1.0f;
	In.bWantsSprint = true;
	In.bIsCrouched = true;
	CHECK(SelectGait(In) == EGait::Crouch);

	In.InputMagnitude = 0.0f;
	CHECK(SelectGait(In) == EGait::Idle);
}

TEST(Gait_SpeedsAreOrdered)
{
	const FMovementSpeeds Speeds;
	CHECK(SpeedForGait(EGait::Crouch, Speeds) < SpeedForGait(EGait::Walk, Speeds));
	CHECK(SpeedForGait(EGait::Walk, Speeds) < SpeedForGait(EGait::Sprint, Speeds));
	CHECK(SpeedForGait(EGait::Idle, Speeds) == SpeedForGait(EGait::Walk, Speeds));
}

// --- Head bob / footsteps -------------------------------------------------------------------

TEST(Phase_WrapsIntoUnitRange)
{
	CHECK(Near(WrapPhase(0.25f), 0.25f));
	CHECK(Near(WrapPhase(1.25f), 0.25f));
	CHECK(Near(WrapPhase(-0.25f), 0.75f));
	CHECK(WrapPhase(1.0f) == 0.0f);
	CHECK(WrapPhase(0.99999994f) < 1.0f);
}

TEST(Phase_AdvanceClampsHitches)
{
	// A 10 m hitch in one frame must not advance more than half a cycle.
	CHECK(Near(AdvancePhase(0.0f, 1000.0f, 150.0f), 0.5f));
	CHECK(Near(AdvancePhase(0.1f, 15.0f, 150.0f), 0.2f));
	CHECK(Near(AdvancePhase(0.3f, 0.0f, 150.0f), 0.3f));
	CHECK(Near(AdvancePhase(0.3f, 10.0f, 0.0f), 0.3f)); // bad config -> no change, no NaN
}

TEST(Footsteps_CountedAtQuarterMarks)
{
	CHECK(CountFootPlants(0.0f, 0.2f) == 0);
	CHECK(CountFootPlants(0.2f, 0.25f) == 1); // landing exactly on the marker counts once
	CHECK(CountFootPlants(0.25f, 0.3f) == 0); // ...and not again on the next frame
	CHECK(CountFootPlants(0.2f, 0.8f) == 2);
	CHECK(CountFootPlants(0.7f, 0.1f) == 1);  // wraps past 1.0
	CHECK(CountFootPlants(0.5f, 0.5f) == 0);
}

TEST(Footsteps_TwoPerCycleOverManyFrames)
{
	// Walk 15 m at 60 fps and walking speed: expect 2 steps per 150 cm cycle = 20 steps.
	float Phase = 0.0f;
	int Steps = 0;
	const float PerFrame = 250.0f / 60.0f;
	float Travelled = 0.0f;
	while (Travelled < 1500.0f - 1e-3f)
	{
		const float Next = AdvancePhase(Phase, PerFrame, StrideCycleLength(EGait::Walk));
		Steps += CountFootPlants(Phase, Next);
		Phase = Next;
		Travelled += PerFrame;
	}
	CHECK(Steps == 20);
}

TEST(HeadBob_ZeroWhenDisabledOrStill)
{
	const FHeadBobParams Params;
	const FHeadBobOffset Off1 = ComputeHeadBob(0.3f, 1.0f, 0.0f, Params);
	CHECK(Off1.Vertical == 0.0f && Off1.Lateral == 0.0f);
	const FHeadBobOffset Off2 = ComputeHeadBob(0.3f, 0.0f, 1.0f, Params);
	CHECK(Off2.Vertical == 0.0f && Off2.Lateral == 0.0f);
}

TEST(HeadBob_LowestAtFootPlant)
{
	const FHeadBobParams Params;
	const FHeadBobOffset Plant = ComputeHeadBob(0.25f, 1.0f, 1.0f, Params);
	CHECK(Near(Plant.Vertical, -Params.VerticalAmplitude));
	CHECK(Near(Plant.Lateral, Params.LateralAmplitude));
	const FHeadBobOffset Mid = ComputeHeadBob(0.5f, 1.0f, 1.0f, Params);
	CHECK(Near(Mid.Vertical, Params.VerticalAmplitude));
}

TEST(HeadBob_ClampsIntensityAndSpeed)
{
	const FHeadBobParams Params;
	const FHeadBobOffset Huge = ComputeHeadBob(0.25f, 100.0f, 7.0f, Params);
	CHECK(Near(Huge.Vertical, -Params.VerticalAmplitude * Params.MaxSpeedScale));
	const FHeadBobOffset Negative = ComputeHeadBob(0.25f, -3.0f, -1.0f, Params);
	CHECK(Negative.Vertical == 0.0f || Near(Negative.Vertical, 0.0f));
}

TEST(Footsteps_LoudnessOrdered)
{
	CHECK(FootstepLoudness(EGait::Idle) == 0.0f);
	CHECK(FootstepLoudness(EGait::Crouch) < FootstepLoudness(EGait::Walk));
	CHECK(FootstepLoudness(EGait::Walk) < FootstepLoudness(EGait::Sprint));
}

// --- Doors ----------------------------------------------------------------------------------

TEST(Door_StepTowardsNeverOvershoots)
{
	CHECK(Near(StepTowards(0.0f, 95.0f, 10.0f), 10.0f));
	CHECK(Near(StepTowards(90.0f, 95.0f, 10.0f), 95.0f));
	CHECK(Near(StepTowards(0.0f, -95.0f, 10.0f), -10.0f));
	CHECK(Near(StepTowards(5.0f, 5.0f, 10.0f), 5.0f));
	CHECK(Near(StepTowards(5.0f, 50.0f, 0.0f), 5.0f));
	CHECK(Near(StepTowards(5.0f, 50.0f, -3.0f), 5.0f));
}

TEST(Door_SwingsAwayFromOpener)
{
	CHECK(ChooseSwingSign(0.8f) == -1.0f);
	CHECK(ChooseSwingSign(-0.8f) == 1.0f);
	CHECK(ChooseSwingSign(0.0f) == -1.0f); // deterministic on the exact plane
}

TEST(Door_ClosedTolerance)
{
	CHECK(IsDoorClosed(0.0f));
	CHECK(IsDoorClosed(-0.4f));
	CHECK(!IsDoorClosed(2.0f));
}

// --- Settings / menus -----------------------------------------------------------------------

TEST(Settings_DefaultsInsideRanges)
{
	for (const FSettingRange& R : {Settings::MouseSensitivity, Settings::GamepadSensitivity,
		     Settings::HeadBobIntensity, Settings::FieldOfView})
	{
		CHECK(R.Min < R.Max);
		CHECK(R.Default >= R.Min && R.Default <= R.Max);
		CHECK(R.Step > 0.0f);
	}
}

TEST(Settings_ClampHandlesNaNAndBounds)
{
	const FSettingRange& Fov = Settings::FieldOfView;
	CHECK(Fov.Clamp(10.0f) == Fov.Min);
	CHECK(Fov.Clamp(500.0f) == Fov.Max);
	CHECK(Fov.Clamp(std::nanf("")) == Fov.Default);
}

TEST(Settings_StepSnapsWithoutDrift)
{
	const FSettingRange& Bob = Settings::HeadBobIntensity;
	float Value = 0.0f;
	for (int i = 0; i < 10; ++i)
	{
		Value = Bob.StepValue(Value, +1);
	}
	CHECK(Value == 1.0f);           // exactly the max, not 0.99999
	CHECK(Bob.StepValue(Value, +1) == 1.0f); // stays clamped
	for (int i = 0; i < 20; ++i)
	{
		Value = Bob.StepValue(Value, -1);
	}
	CHECK(Value == 0.0f);
	CHECK(Near(Settings::MouseSensitivity.StepValue(1.0f, +1), 1.05f));
}

TEST(Menu_WrapIndex)
{
	CHECK(WrapIndex(0, 3) == 0);
	CHECK(WrapIndex(3, 3) == 0);
	CHECK(WrapIndex(-1, 3) == 2);
	CHECK(WrapIndex(-4, 3) == 2);
	CHECK(WrapIndex(5, 0) == 0);
}

int main()
{
	int FailedTests = 0;
	for (const FTestCase& Test : Registry())
	{
		const int Before = GFailures;
		Test.Body();
		const bool bPassed = GFailures == Before;
		FailedTests += bPassed ? 0 : 1;
		std::printf("[%s] %s\n", bPassed ? "PASS" : "FAIL", Test.Name.c_str());
	}
	std::printf("\n%zu tests, %d checks, %d failed checks, %d failed tests\n",
		Registry().size(), GChecks, GFailures, FailedTests);
	return FailedTests == 0 ? 0 : 1;
}
