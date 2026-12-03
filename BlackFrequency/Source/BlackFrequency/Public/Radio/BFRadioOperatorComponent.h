#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Inventory/BFItemUser.h"
#include "SaveSystem/BFSaveParticipant.h"
#include "BFRadioOperatorComponent.generated.h"

class ABFRadio;
class UBFRadioReceiverComponent;

/** One direction-finding bearing: where the player stood and where the antenna pointed. */
USTRUCT(BlueprintType)
struct BLACKFREQUENCY_API FBFRadioBearing
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	FName SignalId;

	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	FVector Origin = FVector::ZeroVector;

	/** Horizontal unit vector. */
	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	FVector Direction = FVector::ForwardVector;
};

USTRUCT()
struct BLACKFREQUENCY_API FBFRadioOperatorSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	bool bHandheldOn = false;

	UPROPERTY()
	float HandheldFrequency = 100.0f;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FBFOnOperatingChanged, bool /*bOperating*/);

/**
 * The player's radio skills: the handheld radio (needs the item), operating a station radio,
 * tuning, responding, tape playback and triangulation. The pawn forwards input verbs here.
 * Also the IBFItemUser for the handheld radio and cassette items.
 */
UCLASS(ClassGroup = (BlackFrequency), meta = (BlueprintSpawnableComponent))
class BLACKFREQUENCY_API UBFRadioOperatorComponent : public UActorComponent, public IBFItemUser, public IBFSaveParticipant
{
	GENERATED_BODY()

public:
	UBFRadioOperatorComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** The pawn's handheld receiver (created by the pawn, attached to its camera). */
	void SetHandheld(UBFRadioReceiverComponent* InHandheld) { Handheld = InHandheld; }
	UBFRadioReceiverComponent* GetHandheld() const { return Handheld; }

	/** The receiver the player is currently using: the station while operating, else the handheld when on. */
	UBFRadioReceiverComponent* GetActiveReceiver() const;

	void BeginOperating(ABFRadio* Radio);
	void EndOperating();
	bool IsOperating() const { return ActiveStation != nullptr; }
	ABFRadio* GetActiveStation() const { return ActiveStation; }

	/** Power toggle: the station while operating, otherwise the handheld (needs the item). */
	void TogglePower();
	void Tune(float Steps);
	void MarkBearing();
	void Respond();
	/** Tape deck: plays the next discovered recording, or stops after the last one. */
	void CyclePlayback();

	const TArray<FBFRadioBearing>& GetBearings() const { return Bearings; }

	FBFOnOperatingChanged OnOperatingChanged;

	// IBFItemUser
	virtual bool HandlesItem(const FBFItemData& Item) const override;
	virtual bool CanUseItem(const FBFItemData& Item, FText& OutReason) const override;
	virtual bool UseItem(const FBFItemData& Item) override;

	// IBFSaveParticipant
	virtual int32 GetLoadOrder() const override { return 40; }
	virtual void WriteSaveData(UBFSaveGame& Save) const override;
	virtual void ReadSaveData(const UBFSaveGame& Save) override;

	/** Item that enables the handheld radio. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Radio")
	FName HandheldItemId = TEXT("Item_Radio_Handheld");

	/** Two bearings must differ by at least this much to triangulate. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Radio", meta = (ClampMin = "1", ClampMax = "80"))
	float MinBearingAngle = 15.0f;

	/** Estimate within this distance (cm) of the real source counts as "located". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Radio", meta = (ClampMin = "10"))
	float LocateTolerance = 400.0f;

	/** Draw the estimated position in development builds. */
	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Radio|Debug")
	bool bDrawTriangulationDebug = true;

private:
	bool HasHandheldItem() const;
	void Triangulate(const FBFRadioBearing& First, const FBFRadioBearing& Second);
	static FText CompassDirection(const FVector& From, const FVector& To);

	UPROPERTY(Transient)
	TObjectPtr<UBFRadioReceiverComponent> Handheld;

	UPROPERTY(Transient)
	TObjectPtr<ABFRadio> ActiveStation;

	TArray<FBFRadioBearing> Bearings;
};
