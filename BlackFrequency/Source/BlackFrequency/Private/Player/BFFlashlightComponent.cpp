#include "Player/BFFlashlightComponent.h"

#include "Components/SpotLightComponent.h"
#include "Core/BFMessageSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Inventory/BFInventoryComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Logic/BFBatteryMath.h"
#include "SaveSystem/BFSaveGame.h"

#define LOCTEXT_NAMESPACE "BFFlashlight"

namespace
{
	const FName RecordKey(TEXT("Flashlight"));
}

UBFFlashlightComponent::UBFFlashlightComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UBFFlashlightComponent::BeginPlay()
{
	Super::BeginPlay();
	FlickerSeed = static_cast<uint32>(GetUniqueID());
	UpdateLight();
}

void UBFFlashlightComponent::SetLight(USpotLightComponent* InLight)
{
	Light = InLight;
	if (Light)
	{
		Light->SetIntensityUnits(ELightUnits::Lumens);
		Light->SetVisibility(false);
	}
}

bool UBFFlashlightComponent::HasFlashlight() const
{
	const UBFInventoryComponent* Inventory = GetOwner() ? GetOwner()->FindComponentByClass<UBFInventoryComponent>() : nullptr;
	return RequiredItemId.IsNone() || (Inventory && Inventory->HasItem(RequiredItemId));
}

bool UBFFlashlightComponent::IsLow() const
{
	return BFLogic::Battery::IsLow(Charge);
}

void UBFFlashlightComponent::PlayClick() const
{
	if (ClickSound && GetOwner())
	{
		UGameplayStatics::PlaySoundAtLocation(this, ClickSound, GetOwner()->GetActorLocation());
	}
}

void UBFFlashlightComponent::Toggle()
{
	if (!bOn && !HasFlashlight())
	{
		UBFMessageSubsystem::Post(this, LOCTEXT("None", "I don't have a flashlight."), 2.0f);
		return;
	}
	bOn = !bOn;
	PlayClick();
	if (bOn && Charge <= 0.0f)
	{
		UBFMessageSubsystem::Post(this, LOCTEXT("Dead", "Nothing. The battery is dead."), 2.5f);
	}
	UpdateLight();
}

void UBFFlashlightComponent::CycleBrightness()
{
	if (!HasFlashlight())
	{
		return;
	}
	BrightnessLevel = (BrightnessLevel + 1) % BFLogic::Battery::BrightnessLevels;
	PlayClick();
	UpdateLight();
}

void UBFFlashlightComponent::SetCranking(bool bCrank)
{
	bCranking = bCrank && HasFlashlight();
	CrankNoiseTimer = 0.0f;
	if (bCranking && CrankSound && GetOwner())
	{
		UGameplayStatics::PlaySoundAtLocation(this, CrankSound, GetOwner()->GetActorLocation());
	}
}

void UBFFlashlightComponent::SetCharge(float NewCharge)
{
	Charge = BFLogic::Battery::Clamp01(NewCharge);
	UpdateLight();
}

void UBFFlashlightComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bOn && !HasFlashlight())
	{
		bOn = false; // the item was removed
	}
	if (bOn)
	{
		const float Before = Charge;
		Charge = BFLogic::Battery::ApplyDrain(Charge, BFLogic::Battery::DrainPerSecond(BrightnessLevel, FullBrightnessLifetime), DeltaTime);
		if (Before > 0.0f && Charge <= 0.0f)
		{
			UBFMessageSubsystem::Post(this, LOCTEXT("Died", "The flashlight dies."), 2.5f);
		}
	}
	if (bCranking)
	{
		Charge = BFLogic::Battery::AddCharge(Charge, CrankChargePerSecond * DeltaTime);
		CrankNoiseTimer -= DeltaTime;
		if (CrankNoiseTimer <= 0.0f)
		{
			CrankNoiseTimer = 0.5f;
			if (APawn* Pawn = Cast<APawn>(GetOwner()))
			{
				Pawn->MakeNoise(CrankNoiseLoudness, Pawn, Pawn->GetActorLocation());
			}
		}
	}
	UpdateLight();
}

void UBFFlashlightComponent::UpdateLight()
{
	if (!Light)
	{
		return;
	}
	const float Time = GetWorld() ? static_cast<float>(GetWorld()->GetTimeSeconds()) : 0.0f;
	const float Output = bOn ? BFLogic::Battery::LightOutput(Charge, BrightnessLevel, Time, FlickerSeed) : 0.0f;
	Light->SetVisibility(Output > 0.0f);
	Light->SetIntensity(MaxIntensityLumens * Output);
}

// --- Items --------------------------------------------------------------------------------------

bool UBFFlashlightComponent::HandlesItem(const FBFItemData& Item) const
{
	return Item.UseType == EBFItemUse::Battery || Item.UseType == EBFItemUse::ToggleFlashlight;
}

bool UBFFlashlightComponent::CanUseItem(const FBFItemData& Item, FText& OutReason) const
{
	if (!HasFlashlight())
	{
		OutReason = LOCTEXT("NoLight", "I have nothing to put this in.");
		return false;
	}
	if (Item.UseType == EBFItemUse::Battery && Charge >= FMath::Min(1.0f, Item.UseAmount) - 0.01f)
	{
		OutReason = LOCTEXT("Full", "The flashlight battery is still good.");
		return false;
	}
	return true;
}

bool UBFFlashlightComponent::UseItem(const FBFItemData& Item)
{
	if (Item.UseType == EBFItemUse::ToggleFlashlight)
	{
		Toggle();
		return true;
	}
	SetCharge(FMath::Max(Charge, Item.UseAmount)); // replacing never makes it worse
	PlayClick();
	UBFMessageSubsystem::Post(this, LOCTEXT("Replaced", "Battery replaced."), 2.0f);
	return true;
}

// --- Save ---------------------------------------------------------------------------------------

void UBFFlashlightComponent::WriteSaveData(UBFSaveGame& Save) const
{
	FBFFlashlightSaveData Data;
	Data.Charge = Charge;
	Data.BrightnessLevel = BrightnessLevel;
	Data.bOn = bOn;
	Save.WriteRecord(RecordKey, Data);
}

void UBFFlashlightComponent::ReadSaveData(const UBFSaveGame& Save)
{
	FBFFlashlightSaveData Data;
	if (Save.ReadRecord(RecordKey, Data))
	{
		Charge = BFLogic::Battery::Clamp01(Data.Charge);
		BrightnessLevel = BFLogic::Battery::ClampLevel(Data.BrightnessLevel);
		bOn = Data.bOn && HasFlashlight();
		bCranking = false;
		UpdateLight();
	}
}

#undef LOCTEXT_NAMESPACE
