#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Inventory/BFItemUser.h"
#include "SaveSystem/BFSaveParticipant.h"
#include "BFVitalsComponent.generated.h"

USTRUCT()
struct BLACKFREQUENCY_API FBFVitalsSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	float Health = 100.0f;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FBFOnHealthChanged, float /*Health*/, float /*Delta*/);

/**
 * Player health, so medical items have something to do. Damage sources arrive with THE
 * LISTENER (Prompt 3); death and checkpoints with Prompt 4. Until then health stops at 1.
 */
UCLASS(ClassGroup = (BlackFrequency), meta = (BlueprintSpawnableComponent))
class BLACKFREQUENCY_API UBFVitalsComponent : public UActorComponent, public IBFItemUser, public IBFSaveParticipant
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Vitals")
	void ApplyDamage(float Amount);

	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Vitals")
	void Heal(float Amount);

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Vitals")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Vitals")
	float GetMaxHealth() const { return MaxHealth; }

	FBFOnHealthChanged OnHealthChanged;

	virtual bool HandlesItem(const FBFItemData& Item) const override { return Item.UseType == EBFItemUse::Medical; }
	virtual bool CanUseItem(const FBFItemData& Item, FText& OutReason) const override;
	virtual bool UseItem(const FBFItemData& Item) override;

	virtual int32 GetLoadOrder() const override { return 40; }
	virtual void WriteSaveData(UBFSaveGame& Save) const override;
	virtual void ReadSaveData(const UBFSaveGame& Save) override;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlackFrequency|Vitals", meta = (ClampMin = "1"))
	float MaxHealth = 100.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "BlackFrequency|Vitals")
	float Health = 100.0f;

private:
	void SetHealth(float NewHealth);
};
