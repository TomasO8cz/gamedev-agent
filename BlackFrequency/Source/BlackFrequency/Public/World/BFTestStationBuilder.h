#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BFTestStationBuilder.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * PROTOTYPE ONLY. Builds a graybox of the main transmission station's radio room from engine
 * primitives at runtime, because no level assets exist yet:
 *
 *   Radio room (8 x 8 m)  --door-->  Storage room (4 x 5 m)
 *   - radio placeholder on a desk     - pickup (cassette tape) on a crate
 *   - light switch for the ceiling lamp
 *
 * Place it in an empty level, or let ABFGameMode spawn it when the level has no PlayerStart.
 * Replace with the real L_TransmissionStation level in Prompt 4; delete this class then.
 */
UCLASS()
class BLACKFREQUENCY_API ABFTestStationBuilder : public AActor
{
	GENERATED_BODY()

public:
	ABFTestStationBuilder();

	/** Builds geometry and props once. Safe to call repeatedly. */
	void BuildIfNeeded();

	/** Where the player should spawn (inside the radio room, facing the door). */
	AActor* GetPlayerSpawnPoint() const { return PlayerSpawnPoint; }

protected:
	virtual void BeginPlay() override;

private:
	UStaticMeshComponent* AddBox(const FVector& Center, const FVector& Size);
	template <typename T>
	T* SpawnProp(const FVector& LocalLocation, float LocalYaw);
	AActor* SpawnLamp(const FVector& LocalLocation, float Lumens, const FLinearColor& Color);

	UPROPERTY(VisibleAnywhere, Category = "Prototype")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> GrayboxMaterial;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> SpawnedActors;

	UPROPERTY(Transient)
	TObjectPtr<AActor> PlayerSpawnPoint;

	bool bBuilt = false;
	int32 BoxCount = 0;
};
