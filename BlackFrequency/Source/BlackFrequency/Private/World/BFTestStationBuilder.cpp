#include "World/BFTestStationBuilder.h"

#include "BlackFrequency.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "Interaction/BFDoor.h"
#include "Interaction/BFLightSwitch.h"
#include "Interaction/BFPickup.h"
#include "Materials/MaterialInterface.h"
#include "Radio/BFFrequencyPuzzle.h"
#include "Radio/BFRadio.h"
#include "Radio/BFRadioInterferenceComponent.h"
#include "Radio/BFRadioReceiverComponent.h"
#include "Radio/BFRadioSignalSubsystem.h"
#include "Radio/BFSignalSourceComponent.h"
#include "World/BFPrototypeContent.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "BFTestStation"

namespace
{
	// Layout in cm, relative to the actor. Floor top is Z = 0. Walls are 20 cm thick.
	constexpr float WallHeight = 300.0f;
	constexpr float Wall = 20.0f;
	constexpr float DoorHalfWidth = 50.0f;
	constexpr float DoorHeight = 210.0f;
}

ABFTestStationBuilder::ABFTestStationBuilder()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	CubeMesh = Cube.Object;
	GrayboxMaterial = Material.Object;
}

void ABFTestStationBuilder::BeginPlay()
{
	Super::BeginPlay();
	BuildIfNeeded();
}

UStaticMeshComponent* ABFTestStationBuilder::AddBox(const FVector& Center, const FVector& Size)
{
	UStaticMeshComponent* Box = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("Graybox_%d"), BoxCount++));
	Box->SetStaticMesh(CubeMesh);
	if (GrayboxMaterial)
	{
		Box->SetMaterial(0, GrayboxMaterial);
	}
	Box->SetupAttachment(Root);
	Box->SetRelativeLocation(Center);
	Box->SetRelativeScale3D(Size / 100.0f); // engine cube is 100 cm
	Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Box->RegisterComponent();
	return Box;
}

template <typename T>
T* ABFTestStationBuilder::SpawnProp(const FVector& LocalLocation, float LocalYaw, TFunctionRef<void(T&)> Configure)
{
	const FTransform World = FTransform(FRotator(0.0f, LocalYaw, 0.0f), LocalLocation) * GetActorTransform();
	T* Actor = GetWorld()->template SpawnActorDeferred<T>(T::StaticClass(), World, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Actor)
	{
		return nullptr;
	}
	Configure(*Actor);
	Actor->FinishSpawning(World);
	SpawnedActors.Add(Actor);
	return Actor;
}

template <typename T>
T* ABFTestStationBuilder::SpawnProp(const FVector& LocalLocation, float LocalYaw)
{
	return SpawnProp<T>(LocalLocation, LocalYaw, [](T&) {});
}

template <typename T>
T* ABFTestStationBuilder::AddSceneComponent(const TCHAR* Name, const FVector& LocalLocation)
{
	T* Component = NewObject<T>(this, Name);
	Component->SetupAttachment(Root);
	Component->SetRelativeLocation(LocalLocation);
	return Component; // the caller configures it, then calls RegisterComponent()
}

ABFPickup* ABFTestStationBuilder::SpawnPickup(const FVector& LocalLocation, float LocalYaw, const FBFItemData& Item, int32 Quantity, FName SaveId)
{
	return SpawnProp<ABFPickup>(LocalLocation, LocalYaw, [&](ABFPickup& Pickup) { Pickup.SetItem(Item, Quantity, SaveId); });
}

AActor* ABFTestStationBuilder::SpawnLamp(const FVector& LocalLocation, float Lumens, const FLinearColor& Color)
{
	const FTransform World = FTransform(LocalLocation) * GetActorTransform();
	APointLight* Lamp = GetWorld()->SpawnActorDeferred<APointLight>(APointLight::StaticClass(), World, this);
	if (!Lamp)
	{
		return nullptr;
	}
	// Runtime-spawned lights must be movable to light anything without a lighting build.
	if (UPointLightComponent* Light = Cast<UPointLightComponent>(Lamp->GetLightComponent()))
	{
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensityUnits(ELightUnits::Lumens);
		Light->SetIntensity(Lumens);
		Light->SetAttenuationRadius(900.0f);
		Light->SetLightColor(Color);
	}
	Lamp->FinishSpawning(World);
	SpawnedActors.Add(Lamp);
	return Lamp;
}

void ABFTestStationBuilder::BuildIfNeeded()
{
	if (bBuilt || !GetWorld())
	{
		return;
	}
	if (!CubeMesh)
	{
		UE_LOG(LogBlackFrequency, Error, TEXT("Test station: /Engine/BasicShapes/Cube not found; cannot build."));
		return;
	}
	bBuilt = true;

	// --- Signals ----------------------------------------------------------------------------
	// Registered before anything that listens, so the first tick already hears them.
	if (UBFRadioSignalSubsystem* Signals = UBFRadioSignalSubsystem::Get(this))
	{
		for (const FBFRadioSignalDefinition& Signal : BFPrototypeContent::Signals())
		{
			Signals->RegisterSignal(Signal);
		}
	}

	// --- Shell ------------------------------------------------------------------------------
	// Radio room: X -400..400, Y -400..400. Storage room: X 420..820, Y -260..260.
	// Closet: X -400..0, Y -630..-420, behind a door in the radio room's south wall.
	AddBox(FVector(200.0f, 0.0f, -5.0f), FVector(1260.0f, 860.0f, 10.0f));             // floor
	AddBox(FVector(200.0f, 0.0f, WallHeight + 5.0f), FVector(1260.0f, 860.0f, 10.0f)); // ceiling
	AddBox(FVector(-205.0f, -545.0f, -5.0f), FVector(450.0f, 230.0f, 10.0f));             // closet floor
	AddBox(FVector(-205.0f, -545.0f, WallHeight + 5.0f), FVector(450.0f, 230.0f, 10.0f)); // closet ceiling

	AddBox(FVector(-410.0f, 0.0f, WallHeight * 0.5f), FVector(Wall, 840.0f, WallHeight)); // radio room west
	AddBox(FVector(0.0f, 410.0f, WallHeight * 0.5f), FVector(840.0f, Wall, WallHeight));  // radio room north

	// Radio room south wall with the closet doorway at X -150..-50.
	constexpr float ClosetDoorX = -100.0f;
	AddBox(FVector(-285.0f, -410.0f, WallHeight * 0.5f), FVector(270.0f, Wall, WallHeight));  // X -420..-150
	AddBox(FVector(185.0f, -410.0f, WallHeight * 0.5f), FVector(470.0f, Wall, WallHeight));   // X -50..420
	AddBox(FVector(ClosetDoorX, -410.0f, (DoorHeight + WallHeight) * 0.5f), FVector(DoorHalfWidth * 2.0f, Wall, WallHeight - DoorHeight));

	// Closet walls.
	AddBox(FVector(-410.0f, -535.0f, WallHeight * 0.5f), FVector(Wall, 230.0f, WallHeight)); // west
	AddBox(FVector(10.0f, -535.0f, WallHeight * 0.5f), FVector(Wall, 230.0f, WallHeight));   // east
	AddBox(FVector(-200.0f, -640.0f, WallHeight * 0.5f), FVector(440.0f, Wall, WallHeight)); // south

	// East wall with a 100 x 210 cm doorway centred on Y = 0.
	const float SegmentLength = 420.0f - DoorHalfWidth;
	AddBox(FVector(410.0f, -(DoorHalfWidth + SegmentLength * 0.5f), WallHeight * 0.5f), FVector(Wall, SegmentLength, WallHeight));
	AddBox(FVector(410.0f, DoorHalfWidth + SegmentLength * 0.5f, WallHeight * 0.5f), FVector(Wall, SegmentLength, WallHeight));
	AddBox(FVector(410.0f, 0.0f, (DoorHeight + WallHeight) * 0.5f), FVector(Wall, DoorHalfWidth * 2.0f, WallHeight - DoorHeight));

	AddBox(FVector(620.0f, 270.0f, WallHeight * 0.5f), FVector(400.0f, Wall, WallHeight));  // storage north
	AddBox(FVector(620.0f, -270.0f, WallHeight * 0.5f), FVector(400.0f, Wall, WallHeight)); // storage south
	AddBox(FVector(830.0f, 0.0f, WallHeight * 0.5f), FVector(Wall, 560.0f, WallHeight));    // storage east

	// --- Furniture --------------------------------------------------------------------------
	AddBox(FVector(-320.0f, 0.0f, 37.5f), FVector(80.0f, 180.0f, 75.0f));   // radio desk
	AddBox(FVector(720.0f, 160.0f, 40.0f), FVector(80.0f, 80.0f, 80.0f));   // storage crate
	AddBox(FVector(-200.0f, -600.0f, 40.0f), FVector(160.0f, 40.0f, 80.0f)); // closet shelf
	AddBox(FVector(-340.0f, 340.0f, 50.0f), FVector(80.0f, 60.0f, 100.0f)); // generator (interference)

	// --- Lights -----------------------------------------------------------------------------
	AActor* RadioRoomLamp = SpawnLamp(FVector(0.0f, 0.0f, WallHeight - 30.0f), 1600.0f, FLinearColor(1.0f, 0.82f, 0.62f));
	SpawnLamp(FVector(620.0f, 0.0f, WallHeight - 30.0f), 350.0f, FLinearColor(0.75f, 0.85f, 1.0f)); // dim, always on
	// The closet has no lamp: it is the flashlight test.

	// --- Radio world ------------------------------------------------------------------------
	// The unknown signal's transmitter, outside the building (east), for triangulation.
	UBFSignalSourceComponent* Source = AddSceneComponent<UBFSignalSourceComponent>(TEXT("UnknownTransmitter"), FVector(300.0f, 1800.0f, 100.0f));
	Source->SignalId = BFPrototypeContent::UnknownSignal;
	Source->RegisterComponent();

	UBFRadioInterferenceComponent* Generator = AddSceneComponent<UBFRadioInterferenceComponent>(TEXT("GeneratorInterference"), FVector(-340.0f, 340.0f, 100.0f));
	Generator->Strength = 0.5f;
	Generator->Radius = 250.0f;
	Generator->RegisterComponent();

	// --- Interactables ----------------------------------------------------------------------
	// Storage door: hinge on the doorway's south jamb; yaw 90 makes the leaf run along +Y.
	SpawnProp<ABFDoor>(FVector(410.0f, -DoorHalfWidth, 0.0f), 90.0f);

	// Closet door: hinge on the west jamb, leaf along +X; locked until the puzzle is solved.
	ABFDoor* ClosetDoor = SpawnProp<ABFDoor>(FVector(ClosetDoorX - DoorHalfWidth, -410.0f, 0.0f), 0.0f,
		[](ABFDoor& Door) { Door.SetLocked(true); });

	if (ABFLightSwitch* Switch = SpawnProp<ABFLightSwitch>(FVector(320.0f, 398.0f, 130.0f), 0.0f))
	{
		Switch->AddControlledLight(RadioRoomLamp);
	}

	ABFRadio* StationRadio = SpawnProp<ABFRadio>(FVector(-320.0f, 0.0f, 75.0f + 15.0f), 0.0f,
		[](ABFRadio& Radio) { Radio.GetReceiver()->StartFrequency = 96.5f; });

	SpawnProp<ABFFrequencyPuzzle>(FVector(-100.0f, -400.0f, 150.0f), 0.0f, [StationRadio, ClosetDoor](ABFFrequencyPuzzle& Puzzle)
	{
		Puzzle.TargetFrequencies = {98.0f, 103.5f, 88.1f}; // read out by SIG_Numbers on 94.1
		Puzzle.WatchedRadio = StationRadio;
		Puzzle.SolvedFlag = BFPrototypeContent::PuzzleSolvedFlag;
		Puzzle.DoorsToUnlock.Add(ClosetDoor);
	});

	// --- Pickups (each has a stable save ID) ------------------------------------------------
	SpawnPickup(FVector(-320.0f, 60.0f, 75.0f + 3.0f), 80.0f, BFPrototypeContent::Flashlight(), 1, TEXT("TS_Flashlight"));
	SpawnPickup(FVector(720.0f, 160.0f, 80.0f + 1.0f), 25.0f, BFPrototypeContent::Cassette(), 1, TEXT("TS_Cassette"));
	SpawnPickup(FVector(700.0f, 130.0f, 80.0f + 5.0f), 0.0f, BFPrototypeContent::Battery(), 2, TEXT("TS_Batteries_Crate"));
	SpawnPickup(FVector(650.0f, -180.0f, 2.0f), 40.0f, BFPrototypeContent::Screwdriver(), 1, TEXT("TS_Screwdriver"));
	SpawnPickup(FVector(-240.0f, -600.0f, 80.0f + 9.0f), 0.0f, BFPrototypeContent::HandheldRadio(), 1, TEXT("TS_HandheldRadio"));
	SpawnPickup(FVector(-150.0f, -600.0f, 80.0f + 2.0f), 0.0f, BFPrototypeContent::Bandage(), 2, TEXT("TS_Bandages"));
	SpawnPickup(FVector(-120.0f, -600.0f, 80.0f + 5.0f), 0.0f, BFPrototypeContent::Battery(), 1, TEXT("TS_Battery_Closet"));

	// --- Player start -----------------------------------------------------------------------
	const FTransform SpawnTransform = FTransform(FRotator::ZeroRotator, FVector(-150.0f, -120.0f, 100.0f)) * GetActorTransform();
	FActorSpawnParameters Params;
	Params.Owner = this;
	PlayerSpawnPoint = GetWorld()->SpawnActor<ATargetPoint>(ATargetPoint::StaticClass(), SpawnTransform, Params);

	UE_LOG(LogBlackFrequency, Log, TEXT("Test station built: %d graybox pieces, %d actors."), BoxCount, SpawnedActors.Num());
}

#undef LOCTEXT_NAMESPACE
