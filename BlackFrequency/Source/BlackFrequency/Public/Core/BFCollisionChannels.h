#pragma once

#include "Engine/EngineTypes.h"

/** Project collision channels. Must match [/Script/Engine.CollisionProfile] in DefaultEngine.ini. */
namespace BFCollision
{
	/** Trace channel used by UBFInteractionComponent. Blocks by default, so walls stop it. */
	inline constexpr ECollisionChannel Interaction = ECC_GameTraceChannel1;
}
