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
 *                Radio room (8 x 8 m)  --door-->  Storage room (4 x 5 m)
 *                - station radio + flashlight     - cassette, batteries, screwdriver
 *                - light switch, generator (radio interference)
 *                       |
 *                 puzzle-locked door
 *                       |
 *                Closet (4 x 2 m): handheld receiver, bandage
 *
 * It also registers the prototype radio signals (World/BFPrototypeContent.h), places the
 * transmitter of the unknown signal outside the building (to triangulate), and wires the
 * frequency puzzle that opens the closet. Walkthrough: Documentation/TESTING_PLAN.md.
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
	/** Spawns T at a location relative to the station; Configure runs before BeginPlay. */
	template <typename T>
	T* SpawnProp(const FVector& LocalLocation, float LocalYaw, TFunctionRef<void(T&)> Configure);
	template <typename T>
	T* SpawnProp(const FVector& LocalLocation, float LocalYaw);
	template <typename T>
	T* AddSceneComponent(const TCHAR* Name, const FVector& LocalLocation);
	class ABFPickup* SpawnPickup(const FVector& LocalLocation, float LocalYaw, const struct FBFItemData& Item, int32 Quantity, FName SaveId);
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
