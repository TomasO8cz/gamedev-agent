#include "Player/BFPlayerController.h"

#include "BlackFrequency.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/BFInputConfig.h"

ABFPlayerController::ABFPlayerController()
{
	bShowMouseCursor = false;
	// Mouse hover/click on the canvas pause menu (AHUD hit boxes).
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
	Input->BindAction(Config->MenuUp, ETriggerEvent::Started, this, &ABFPlayerController::HandleMenuUp);
	Input->BindAction(Config->MenuDown, ETriggerEvent::Started, this, &ABFPlayerController::HandleMenuDown);
	Input->BindAction(Config->MenuLeft, ETriggerEvent::Started, this, &ABFPlayerController::HandleMenuLeft);
	Input->BindAction(Config->MenuRight, ETriggerEvent::Started, this, &ABFPlayerController::HandleMenuRight);
	Input->BindAction(Config->MenuConfirm, ETriggerEvent::Started, this, &ABFPlayerController::HandleMenuConfirm);
	Input->BindAction(Config->MenuBack, ETriggerEvent::Started, this, &ABFPlayerController::HandleMenuBack);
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
	Subsystem->AddMappingContext(bPauseMenuOpen ? Config->MenuContext : Config->GameplayContext, 0);
}

void ABFPlayerController::OpenPauseMenu()
{
	if (bPauseMenuOpen)
	{
		return;
	}
	bPauseMenuOpen = true;
	SetPause(true);
	bShowMouseCursor = true;
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	SetInputMode(Mode);
	RefreshInputContexts();
	OnPauseMenuChanged.Broadcast(true);
}

void ABFPlayerController::ClosePauseMenu()
{
	if (!bPauseMenuOpen)
	{
		return;
	}
	bPauseMenuOpen = false;
	OnPauseMenuChanged.Broadcast(false);
	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());
	RefreshInputContexts();
	SetPause(false);
}

void ABFPlayerController::QuitToDesktop()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

void ABFPlayerController::HandlePause()
{
	if (bPauseMenuOpen)
	{
		ClosePauseMenu();
	}
	else
	{
		OpenPauseMenu();
	}
}

// Menu input is broadcast; the UI layer owns navigation state.
void ABFPlayerController::HandleMenuUp() { OnMenuCommand.Broadcast(EBFMenuCommand::Up); }
void ABFPlayerController::HandleMenuDown() { OnMenuCommand.Broadcast(EBFMenuCommand::Down); }
void ABFPlayerController::HandleMenuLeft() { OnMenuCommand.Broadcast(EBFMenuCommand::Left); }
void ABFPlayerController::HandleMenuRight() { OnMenuCommand.Broadcast(EBFMenuCommand::Right); }
void ABFPlayerController::HandleMenuConfirm() { OnMenuCommand.Broadcast(EBFMenuCommand::Confirm); }
void ABFPlayerController::HandleMenuBack() { OnMenuCommand.Broadcast(EBFMenuCommand::Back); }
