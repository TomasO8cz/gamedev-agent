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
#include "Radio/BFRadioPlaceholder.h"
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
T* ABFTestStationBuilder::SpawnProp(const FVector& LocalLocation, float LocalYaw)
{
	const FTransform Local(FRotator(0.0f, LocalYaw, 0.0f), LocalLocation);
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	T* Actor = GetWorld()->SpawnActor<T>(T::StaticClass(), Local * GetActorTransform(), Params);
	if (Actor)
	{
		SpawnedActors.Add(Actor);
	}
	return Actor;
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

	// --- Shell ------------------------------------------------------------------------------
	// Radio room: X -400..400, Y -400..400. Storage room: X 420..820, Y -260..260.
	AddBox(FVector(200.0f, 0.0f, -5.0f), FVector(1260.0f, 860.0f, 10.0f));             // floor
	AddBox(FVector(200.0f, 0.0f, WallHeight + 5.0f), FVector(1260.0f, 860.0f, 10.0f)); // ceiling

	AddBox(FVector(-410.0f, 0.0f, WallHeight * 0.5f), FVector(Wall, 840.0f, WallHeight)); // radio room west
	AddBox(FVector(0.0f, 410.0f, WallHeight * 0.5f), FVector(840.0f, Wall, WallHeight));  // radio room north
	AddBox(FVector(0.0f, -410.0f, WallHeight * 0.5f), FVector(840.0f, Wall, WallHeight)); // radio room south

	// East wall with a 100 x 210 cm doorway centred on Y = 0.
	const float SegmentLength = 420.0f - DoorHalfWidth;
	AddBox(FVector(410.0f, -(DoorHalfWidth + SegmentLength * 0.5f), WallHeight * 0.5f), FVector(Wall, SegmentLength, WallHeight));
	AddBox(FVector(410.0f, DoorHalfWidth + SegmentLength * 0.5f, WallHeight * 0.5f), FVector(Wall, SegmentLength, WallHeight));
	AddBox(FVector(410.0f, 0.0f, (DoorHeight + WallHeight) * 0.5f), FVector(Wall, DoorHalfWidth * 2.0f, WallHeight - DoorHeight));

	AddBox(FVector(620.0f, 270.0f, WallHeight * 0.5f), FVector(400.0f, Wall, WallHeight));  // storage north
	AddBox(FVector(620.0f, -270.0f, WallHeight * 0.5f), FVector(400.0f, Wall, WallHeight)); // storage south
	AddBox(FVector(830.0f, 0.0f, WallHeight * 0.5f), FVector(Wall, 560.0f, WallHeight));    // storage east

	// --- Furniture --------------------------------------------------------------------------
	AddBox(FVector(-320.0f, 0.0f, 37.5f), FVector(80.0f, 180.0f, 75.0f)); // radio desk
	AddBox(FVector(720.0f, 160.0f, 40.0f), FVector(80.0f, 80.0f, 80.0f)); // storage crate

	// --- Lights -----------------------------------------------------------------------------
	AActor* RadioRoomLamp = SpawnLamp(FVector(0.0f, 0.0f, WallHeight - 30.0f), 1600.0f, FLinearColor(1.0f, 0.82f, 0.62f));
	SpawnLamp(FVector(620.0f, 0.0f, WallHeight - 30.0f), 350.0f, FLinearColor(0.75f, 0.85f, 1.0f)); // dim, always on

	// --- Interactables ----------------------------------------------------------------------
	// Door: hinge on the doorway's south jamb; yaw 90 makes the leaf run along +Y.
	SpawnProp<ABFDoor>(FVector(410.0f, -DoorHalfWidth, 0.0f), 90.0f);

	if (ABFLightSwitch* Switch = SpawnProp<ABFLightSwitch>(FVector(320.0f, 398.0f, 130.0f), 0.0f))
	{
		Switch->AddControlledLight(RadioRoomLamp);
	}

	SpawnProp<ABFRadioPlaceholder>(FVector(-320.0f, 0.0f, 75.0f + 12.5f), 0.0f);

	if (ABFPickup* Tape = SpawnProp<ABFPickup>(FVector(720.0f, 160.0f, 80.0f + 1.0f), 25.0f))
	{
		FBFItemData Item;
		Item.ItemId = TEXT("Item_CassetteTape_Prototype");
		Item.DisplayName = LOCTEXT("TapeName", "Unlabelled Cassette");
		Item.Description = LOCTEXT("TapeDesc", "A worn cassette. Someone scratched a number into the label: 91.7\nThe tape inside has been rewound to the very start.");
		Item.Category = EBFItemCategory::Quest;
		Tape->SetItem(Item);
	}

	// --- Player start -----------------------------------------------------------------------
	const FTransform SpawnTransform = FTransform(FRotator::ZeroRotator, FVector(-150.0f, -120.0f, 100.0f)) * GetActorTransform();
	FActorSpawnParameters Params;
	Params.Owner = this;
	PlayerSpawnPoint = GetWorld()->SpawnActor<ATargetPoint>(ATargetPoint::StaticClass(), SpawnTransform, Params);

	UE_LOG(LogBlackFrequency, Log, TEXT("Test station built: %d graybox pieces, %d actors."), BoxCount, SpawnedActors.Num());
}

#undef LOCTEXT_NAMESPACE
