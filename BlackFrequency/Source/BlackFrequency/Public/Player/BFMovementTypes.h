#pragma once

#include "CoreMinimal.h"
#include "Logic/BFMovementMath.h"
#include "BFMovementTypes.generated.h"

/** Blueprint-visible mirror of BFLogic::EGait. Keep the order identical. */
UENUM(BlueprintType)
enum class EBFMovementGait : uint8
{
	Idle,
	Walk,
	Sprint,
	Crouch
};

inline EBFMovementGait ToBlueprintGait(BFLogic::EGait Gait)
{
	return static_cast<EBFMovementGait>(static_cast<uint8>(Gait));
}

inline BFLogic::EGait ToLogicGait(EBFMovementGait Gait)
{
	return static_cast<BFLogic::EGait>(static_cast<uint8>(Gait));
}

static_assert(static_cast<uint8>(EBFMovementGait::Crouch) == static_cast<uint8>(BFLogic::EGait::Crouch),
	"EBFMovementGait must mirror BFLogic::EGait");
