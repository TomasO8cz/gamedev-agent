#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BFInputConfig.generated.h"

class UInputAction;
class UInputMappingContext;

/**
 * Every Enhanced Input action and mapping context the game uses, in one place.
 *
 * Two ways to get one:
 *  - Author a DA_InputConfig asset in the editor (IA_/IMC_ assets) and assign it on the
 *    player controller Blueprint. This is the production path and enables key remapping.
 *  - CreateDefaultConfig() builds the same actions and default bindings in code. The
 *    prototype uses this so it is playable before any input assets exist.
 */
UCLASS(BlueprintType)
class BLACKFREQUENCY_API UBFInputConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Builds the default keyboard/mouse + gamepad bindings as transient objects. */
	static UBFInputConfig* CreateDefaultConfig(UObject* Outer);

	/** True when every action and context is assigned. */
	bool IsComplete() const;

	// --- Contexts ---------------------------------------------------------------------------

	/** Movement, look, interaction, inspection. Priority 0. */
	UPROPERTY(EditAnywhere, Category = "Contexts")
	TObjectPtr<UInputMappingContext> GameplayContext;

	/** Menu navigation. Replaces the gameplay context while a menu is open. */
	UPROPERTY(EditAnywhere, Category = "Contexts")
	TObjectPtr<UInputMappingContext> MenuContext;

	/** Inventory screen: menu navigation + inspect + close. The world keeps running. */
	UPROPERTY(EditAnywhere, Category = "Contexts")
	TObjectPtr<UInputMappingContext> InventoryContext;

	// --- Gameplay actions -------------------------------------------------------------------

	/** Axis2D. X = right, Y = forward. */
	UPROPERTY(EditAnywhere, Category = "Gameplay")
	TObjectPtr<UInputAction> Move;

	/** Axis2D, per-frame mouse delta. Y already negated so positive = look up. */
	UPROPERTY(EditAnywhere, Category = "Gameplay")
	TObjectPtr<UInputAction> LookMouse;

	/** Axis2D, stick deflection (-1..1); scaled by delta time in code. */
	UPROPERTY(EditAnywhere, Category = "Gameplay")
	TObjectPtr<UInputAction> LookGamepad;

	UPROPERTY(EditAnywhere, Category = "Gameplay")
	TObjectPtr<UInputAction> Sprint;

	UPROPERTY(EditAnywhere, Category = "Gameplay")
	TObjectPtr<UInputAction> Crouch;

	/** Interact, and "take" while inspecting. */
	UPROPERTY(EditAnywhere, Category = "Gameplay")
	TObjectPtr<UInputAction> Interact;

	/** Put an inspected object back. */
	UPROPERTY(EditAnywhere, Category = "Gameplay")
	TObjectPtr<UInputAction> InspectBack;

	UPROPERTY(EditAnywhere, Category = "Gameplay|Flashlight")
	TObjectPtr<UInputAction> Flashlight;

	UPROPERTY(EditAnywhere, Category = "Gameplay|Flashlight")
	TObjectPtr<UInputAction> FlashlightBrightness;

	/** Hold to crank the flashlight dynamo. */
	UPROPERTY(EditAnywhere, Category = "Gameplay|Flashlight")
	TObjectPtr<UInputAction> FlashlightCrank;

	/** Handheld power, or the station's while operating it. */
	UPROPERTY(EditAnywhere, Category = "Gameplay|Radio")
	TObjectPtr<UInputAction> RadioToggle;

	/** Axis1D in band steps: mouse wheel notches, or repeating pulses from held keys/D-pad. */
	UPROPERTY(EditAnywhere, Category = "Gameplay|Radio")
	TObjectPtr<UInputAction> RadioTune;

	UPROPERTY(EditAnywhere, Category = "Gameplay|Radio")
	TObjectPtr<UInputAction> RadioMarkBearing;

	UPROPERTY(EditAnywhere, Category = "Gameplay|Radio")
	TObjectPtr<UInputAction> RadioRespond;

	UPROPERTY(EditAnywhere, Category = "Gameplay|Radio")
	TObjectPtr<UInputAction> RadioPlayback;

	/** Opens/closes the inventory. Present in the gameplay and inventory contexts. */
	UPROPERTY(EditAnywhere, Category = "Gameplay")
	TObjectPtr<UInputAction> Inventory;

	/** Opens/closes the pause menu. Present in all contexts; triggers while paused. */
	UPROPERTY(EditAnywhere, Category = "Gameplay")
	TObjectPtr<UInputAction> Pause;

	// --- Menu actions (all trigger while paused) ---------------------------------------------

	UPROPERTY(EditAnywhere, Category = "Menu")
	TObjectPtr<UInputAction> MenuUp;

	UPROPERTY(EditAnywhere, Category = "Menu")
	TObjectPtr<UInputAction> MenuDown;

	UPROPERTY(EditAnywhere, Category = "Menu")
	TObjectPtr<UInputAction> MenuLeft;

	UPROPERTY(EditAnywhere, Category = "Menu")
	TObjectPtr<UInputAction> MenuRight;

	UPROPERTY(EditAnywhere, Category = "Menu")
	TObjectPtr<UInputAction> MenuConfirm;

	UPROPERTY(EditAnywhere, Category = "Menu")
	TObjectPtr<UInputAction> MenuBack;

	/** Inventory: inspect the selected item. */
	UPROPERTY(EditAnywhere, Category = "Menu")
	TObjectPtr<UInputAction> MenuInspect;
};
