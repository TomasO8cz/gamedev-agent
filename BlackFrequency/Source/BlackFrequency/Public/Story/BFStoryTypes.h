#pragma once

#include "CoreMinimal.h"
#include "Logic/BFInventoryRules.h"
#include "BFStoryTypes.generated.h"

/** Blueprint-visible mirror of BFLogic::ECompare. Keep the order identical. */
UENUM(BlueprintType)
enum class EBFFlagComparison : uint8
{
	Equal,
	NotEqual,
	Greater,
	GreaterOrEqual,
	Less,
	LessOrEqual
};

static_assert(static_cast<uint8>(EBFFlagComparison::LessOrEqual) == static_cast<uint8>(BFLogic::ECompare::LessOrEqual),
	"EBFFlagComparison must mirror BFLogic::ECompare");

/** "Flag <Comparison> Value". Unset flags read as 0. The default means "flag is set". */
USTRUCT(BlueprintType)
struct BLACKFREQUENCY_API FBFFlagCondition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story")
	FName Flag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story")
	EBFFlagComparison Comparison = EBFFlagComparison::GreaterOrEqual;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story")
	int32 Value = 1;
};
