#include "Player/BFPlayerController.h"

#include "BlackFrequency.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/BFFlashlightComponent.h"
#include "Player/BFInputConfig.h"
#include "Player/BFVitalsComponent.h"
#include "Story/BFStoryFlagSubsystem.h"

ABFPlayerController::ABFPlayerController()
{
	bShowMouseCursor = false;
	// Mouse hover/click on the canvas menus (AHUD hit boxes).
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

UBFInputConfig* ABFPlayerController::GetInputConfig()
{
	if (!ActiveInputConfig)
	{
		if (InputConfigAsset && InputConfigAsset->IsComplete())
		{
			ActiveInputConfig = InputConfigAsset;
		}
		else
		{
			if (InputConfigAsset)
			{
				UE_LOG(LogBlackFrequency, Warning, TEXT("InputConfigAsset %s is incomplete; using code defaults."), *GetNameSafe(InputConfigAsset));
			}
			ActiveInputConfig = UBFInputConfig::CreateDefaultConfig(this);
		}
	}
	return ActiveInputConfig;
}

void ABFPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (IsLocalController())
	{
		SetInputMode(FInputModeGameOnly());
		RefreshInputContexts();
	}
}

void ABFPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	const UBFInputConfig* Config = GetInputConfig();
	if (!Input)
	{
		UE_LOG(LogBlackFrequency, Error, TEXT("InputComponent is not an EnhancedInputComponent. Check Config/DefaultInput.ini."));
		return;
	}

	Input->BindAction(Config->Pause, ETriggerEvent::Started, this, &ABFPlayerController::HandlePause);
	Input->BindAction(Config->Inventory, ETriggerEvent::Started, this, &ABFPlayerController::HandleInventory);
	Input->BindAction(Config->MenuUp, ETriggerEvent::Started, this, &ABFPlayerController::HandleMenuUp);
	Input->BindAction(Config->MenuDown, ETriggerEvent::Started, this, &ABFPlayerController::HandleMenuDown);
	Input->BindAction(Config->MenuLeft, ETriggerEvent::Started, this, &ABFPlayerController::HandleMenuLeft);
	Input->BindAction(Config->MenuRight, ETriggerEvent::Started, this, &ABFPlayerController::HandleMenuRight);
	Input->BindAction(Config->MenuConfirm, ETriggerEvent::Started, this, &ABFPlayerController::HandleMenuConfirm);
	Input->BindAction(Config->MenuBack, ETriggerEvent::Started, this, &ABFPlayerController::HandleMenuBack);
	Input->BindAction(Config->MenuInspect, ETriggerEvent::Started, this, &ABFPlayerController::HandleMenuInspect);
}

void ABFPlayerController::RefreshInputContexts()
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (!Subsystem)
	{
		return;
	}
	const UBFInputConfig* Config = GetInputConfig();
	Subsystem->ClearAllMappings();
	switch (UIMode)
	{
	case EBFUIMode::PauseMenu: Subsystem->AddMappingContext(Config->MenuContext, 0); break;
	case EBFUIMode::Inventory: Subsystem->AddMappingContext(Config->InventoryContext, 0); break;
	default:                   Subsystem->AddMappingContext(Config->GameplayContext, 0); break;
	}
}

void ABFPlayerController::SetUIMode(EBFUIMode NewMode)
{
	if (UIMode == NewMode)
	{
		return;
	}
	UIMode = NewMode;
	SetPause(NewMode == EBFUIMode::PauseMenu);
	bShowMouseCursor = NewMode != EBFUIMode::Gameplay;
	if (NewMode == EBFUIMode::Gameplay)
	{
		SetInputMode(FInputModeGameOnly());
	}
	else
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		SetInputMode(Mode);
	}
	RefreshInputContexts();
	OnUIModeChanged.Broadcast(NewMode);
	OnPauseMenuChanged.Broadcast(NewMode == EBFUIMode::PauseMenu);
}

void ABFPlayerController::OpenPauseMenu()
{
	SetUIMode(EBFUIMode::PauseMenu);
}

void ABFPlayerController::ClosePauseMenu()
{
	if (UIMode == EBFUIMode::PauseMenu)
	{
		SetUIMode(EBFUIMode::Gameplay);
	}
}

void ABFPlayerController::OpenInventory()
{
	if (UIMode == EBFUIMode::Gameplay)
	{
		SetUIMode(EBFUIMode::Inventory);
	}
}

void ABFPlayerController::CloseInventory()
{
	if (UIMode == EBFUIMode::Inventory)
	{
		SetUIMode(EBFUIMode::Gameplay);
	}
}

void ABFPlayerController::QuitToDesktop()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

void ABFPlayerController::HandlePause()
{
	// From the inventory, Pause goes straight to the pause menu; closing it returns to gameplay.
	if (UIMode == EBFUIMode::PauseMenu)
	{
		ClosePauseMenu();
	}
	else
	{
		OpenPauseMenu();
	}
}

void ABFPlayerController::HandleInventory()
{
	if (UIMode == EBFUIMode::Inventory)
	{
		CloseInventory();
	}
	else
	{
		OpenInventory();
	}
}

// Menu input is broadcast; the UI layer owns navigation state.
void ABFPlayerController::HandleMenuUp() { OnMenuCommand.Broadcast(EBFMenuCommand::Up); }
void ABFPlayerController::HandleMenuDown() { OnMenuCommand.Broadcast(EBFMenuCommand::Down); }
void ABFPlayerController::HandleMenuLeft() { OnMenuCommand.Broadcast(EBFMenuCommand::Left); }
void ABFPlayerController::HandleMenuRight() { OnMenuCommand.Broadcast(EBFMenuCommand::Right); }
void ABFPlayerController::HandleMenuConfirm() { OnMenuCommand.Broadcast(EBFMenuCommand::Confirm); }
void ABFPlayerController::HandleMenuBack() { OnMenuCommand.Broadcast(EBFMenuCommand::Back); }
void ABFPlayerController::HandleMenuInspect() { OnMenuCommand.Broadcast(EBFMenuCommand::Inspect); }

// --- Cheats ---------------------------------------------------------------------------------------

void ABFPlayerController::BFDamage(float Amount)
{
	if (UBFVitalsComponent* Vitals = GetPawn() ? GetPawn()->FindComponentByClass<UBFVitalsComponent>() : nullptr)
	{
		Vitals->ApplyDamage(Amount);
	}
}

void ABFPlayerController::BFSetFlag(FName Flag, int32 Value)
{
	if (UBFStoryFlagSubsystem* Flags = UBFStoryFlagSubsystem::Get(this))
	{
		Flags->SetFlag(Flag, Value);
	}
}

void ABFPlayerController::BFBattery(float Charge)
{
	if (UBFFlashlightComponent* Flashlight = GetPawn() ? GetPawn()->FindComponentByClass<UBFFlashlightComponent>() : nullptr)
	{
		Flashlight->SetCharge(Charge);
	}
}
