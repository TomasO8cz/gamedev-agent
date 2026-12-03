#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "BFPlayerController.generated.h"

class UBFInputConfig;

/** Menu input, already translated from keys/buttons. The UI layer subscribes to it. */
enum class EBFMenuCommand : uint8
{
	Up,
	Down,
	Left,
	Right,
	Confirm,
	Back,
	/** Inventory only: inspect the selected item. */
	Inspect
};

/** Which screen owns input. Only one at a time. */
enum class EBFUIMode : uint8
{
	Gameplay,
	PauseMenu,
	/** The world keeps running while the inventory is open. */
	Inventory
};

/**
 * Owns input configuration and input *modes* (gameplay, pause menu, inventory). Menu input is broadcast as
 * EBFMenuCommand; the HUD subscribes, so Player/ never includes UI/. Contains no gameplay or
 * object-specific logic: the pawn handles verbs, world objects handle their own behavior
 * through IBFInteractable.
 */
UCLASS()
class BLACKFREQUENCY_API ABFPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ABFPlayerController();

	/** The active input config: the assigned asset, or a code-built default. Never null. */
	UBFInputConfig* GetInputConfig();

	/** Re-applies mapping contexts for the current mode (gameplay or menu). */
	void RefreshInputContexts();

	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Menu")
	void OpenPauseMenu();

	UFUNCTION(BlueprintCallable, Category = "BlackFrequency|Menu")
	void ClosePauseMenu();

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Menu")
	bool IsPauseMenuOpen() const { return UIMode == EBFUIMode::PauseMenu; }

	void OpenInventory();
	void CloseInventory();
	bool IsInventoryOpen() const { return UIMode == EBFUIMode::Inventory; }
	EBFUIMode GetUIMode() const { return UIMode; }

	/** Called by look handlers so prompts can show keyboard or gamepad glyphs. */
	void NotifyInputDevice(bool bGamepad) { bUsingGamepad = bGamepad; }

	UFUNCTION(BlueprintPure, Category = "BlackFrequency|Input")
	bool IsUsingGamepad() const { return bUsingGamepad; }

	/** Ends the game (packaged) or the PIE session (editor). */
	void QuitToDesktop();

	DECLARE_MULTICAST_DELEGATE_OneParam(FBFOnPauseMenuChanged, bool /*bOpen*/);
	FBFOnPauseMenuChanged OnPauseMenuChanged;

	DECLARE_MULTICAST_DELEGATE_OneParam(FBFOnMenuCommand, EBFMenuCommand);
	FBFOnMenuCommand OnMenuCommand;

	DECLARE_MULTICAST_DELEGATE_OneParam(FBFOnUIModeChanged, EBFUIMode);
	FBFOnUIModeChanged OnUIModeChanged;

	// --- Development cheats: console commands (the console is not available in Shipping) -----

	/** BFDamage 30 - hurt the player (to test medical items). */
	UFUNCTION(Exec)
	void BFDamage(float Amount);

	/** BFSetFlag Signal_Unknown_Answered 1 - write a story flag. */
	UFUNCTION(Exec)
	void BFSetFlag(FName Flag, int32 Value);

	/** BFBattery 0.1 - set the flashlight charge (0..1). */
	UFUNCTION(Exec)
	void BFBattery(float Charge);

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	void SetUIMode(EBFUIMode NewMode);
	void HandlePause();
	void HandleInventory();
	void HandleMenuInspect();
	void HandleMenuUp();
	void HandleMenuDown();
	void HandleMenuLeft();
	void HandleMenuRight();
	void HandleMenuConfirm();
	void HandleMenuBack();

	/** Optional authored config (DA_InputConfig). When unset, defaults are built in code. */
	UPROPERTY(EditDefaultsOnly, Category = "BlackFrequency|Input")
	TObjectPtr<UBFInputConfig> InputConfigAsset;

private:
	UPROPERTY(Transient)
	TObjectPtr<UBFInputConfig> ActiveInputConfig;

	EBFUIMode UIMode = EBFUIMode::Gameplay;
	bool bUsingGamepad = false;
};
