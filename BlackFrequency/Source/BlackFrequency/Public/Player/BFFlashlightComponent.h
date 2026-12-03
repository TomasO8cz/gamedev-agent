#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Inventory/BFItemUser.h"
#include "SaveSystem/BFSaveParticipant.h"
#include "BFFlashlightComponent.generated.h"

class USoundBase;
class USpotLightComponent;

USTRUCT()
struct BLACKFREQUENCY_API FBFFlashlightSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	float Charge = 1.0f;

	UPROPERTY()
	int32 BrightnessLevel = 2;

	UPROPERTY()
	bool bOn = false;
};

/**
 * Battery-powered flashlight: drains while on (faster when brighter), flickers when low,
 * recharges with a hand crank (noisy) or a replacement battery item. Drives a spotlight the
 * pawn creates. Rules: Logic/BFBatteryMath.h.
 */
UCLASS(ClassGroup = (BlackFrequency), meta = (BlueprintSpawnableComponent))
class BLACKFREQUENCY_API UBFFlashlightComponent : public UActorComponent, public IBFItemUser, public IBFSaveParticipant
{
	GENERATED_BODY()

public:
	UBFFlashlightComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void SetLight(USpotLightComponent* InLight);

	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Flashlight")
	void Toggle();

	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Flashlight")
	void CycleBrightness();

	/** Hold to crank. Interrupted by turning away from it (released input). */
	void SetCranking(bool bCrank);

	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Flashlight")
	void SetCharge(float NewCharge);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Flashlight")
	float GetCharge() const { return Charge; }

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Flashlight")
	bool IsOn() const { return bOn; }

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Flashlight")
	bool IsLow() const;

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Flashlight")
	int32 GetBrightnessLevel() const { return BrightnessLevel; }

	bool IsCranking() const { return bCranking; }

	/** True once the player carries the flashlight item (or none is required). */
	bool HasFlashlight() const;

	// IBFItemUser
	virtual bool HandlesItem(const FBFItemData& Item) const override;
	virtual bool CanUseItem(const FBFItemData& Item, FText& OutReason) const override;
	virtual bool UseItem(const FBFItemData& Item) override;

	// IBFSaveParticipant
	virtual int32 GetLoadOrder() const override { return 40; }
	virtual void WriteSaveData(UBFSaveGame& Save) const override;
	virtual void ReadSaveData(const UBFSaveGame& Save) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Flashlight")
	FName RequiredItemId = TEXT("Item_Flashlight");

	/** Seconds a full battery lasts at the highest brightness. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Flashlight", meta = (ClampMin = "1"))
	float FullBrightnessLifetime = 300.0f;

	/** Charge per second while cranking. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Flashlight", meta = (ClampMin = "0"))
	float CrankChargePerSecond = 0.02f;

	/** Loudness of the crank for AI hearing (Prompt 3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Flashlight", meta = (ClampMin = "0", ClampMax = "1"))
	float CrankNoiseLoudness = 0.6f;

	/** Light intensity (lumens) at full brightness and charge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Flashlight", meta = (ClampMin = "0"))
	float MaxIntensityLumens = 1200.0f;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Flashlight|Audio")
	TObjectPtr<USoundBase> ClickSound;

	UPROPERTY(EditAnywhere, Category = "BlackFrequency|Flashlight|Audio")
	TObjectPtr<USoundBase> CrankSound;

protected:
	virtual void BeginPlay() override;

private:
	void UpdateLight();
	void PlayClick() const;

	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> Light;

	float Charge = 1.0f;
	int32 BrightnessLevel = 2;
	bool bOn = false;
	bool bCranking = false;
	float CrankNoiseTimer = 0.0f;
	uint32 FlickerSeed = 0;
};
