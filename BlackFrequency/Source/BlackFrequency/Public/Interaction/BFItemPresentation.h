#pragma once

#include "CoreMinimal.h"

class UStaticMeshComponent;
struct FBFItemData;

/** Shared look for an item in the world and in inspection: its mesh, or a scaled placeholder cube. */
namespace BFItemPresentation
{
	BLACKFREQUENCY_API void Apply(UStaticMeshComponent& Mesh, const FBFItemData& Item);
}
