#include "Player/BFVitalsComponent.h"

#include "Core/BFMessageSubsystem.h"
#include "SaveSystem/BFSaveGame.h"

#define LOCTEXT_NAMESPACE "BFVitals"

namespace
{
	const FName RecordKey(TEXT("Vitals"));
}

void UBFVitalsComponent::SetHealth(float NewHealth)
{
	// No death until Prompt 4: keep the player alive at 1 HP.
	const float Clamped = FMath::Clamp(NewHealth, 1.0f, MaxHealth);
	const float Delta = Clamped - Health;
	Health = Clamped;
	if (!FMath::IsNearlyZero(Delta))
	{
		OnHealthChanged.Broadcast(Health, Delta);
	}
}

void UBFVitalsComponent::ApplyDamage(float Amount)
{
	SetHealth(Health - FMath::Max(0.0f, Amount));
}

void UBFVitalsComponent::Heal(float Amount)
{
	SetHealth(Health + FMath::Max(0.0f, Amount));
}

bool UBFVitalsComponent::CanUseItem(const FBFItemData& Item, FText& OutReason) const
{
	if (Health >= MaxHealth - KINDA_SMALL_NUMBER)
	{
		OutReason = LOCTEXT("NotHurt", "I'm not hurt.");
		return false;
	}
	return true;
}

bool UBFVitalsComponent::UseItem(const FBFItemData& Item)
{
	Heal(Item.UseAmount);
	UBFMessageSubsystem::Post(this, FText::Format(LOCTEXT("Used", "Used {0}."), Item.DisplayName), 2.0f);
	return true;
}

void UBFVitalsComponent::WriteSaveData(UBFSaveGame& Save) const
{
	FBFVitalsSaveData Data;
	Data.Health = Health;
	Save.WriteRecord(RecordKey, Data);
}

void UBFVitalsComponent::ReadSaveData(const UBFSaveGame& Save)
{
	FBFVitalsSaveData Data;
	if (Save.ReadRecord(RecordKey, Data))
	{
		SetHealth(Data.Health);
	}
}

#undef LOCTEXT_NAMESPACE
