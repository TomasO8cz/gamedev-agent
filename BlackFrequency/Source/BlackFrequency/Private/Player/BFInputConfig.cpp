#include "Player/BFInputConfig.h"

#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

namespace
{
	UInputAction* MakeAction(UObject* Outer, const TCHAR* Name, EInputActionValueType ValueType, bool bTriggerWhenPaused)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, FName(Name), RF_Transient);
		Action->ValueType = ValueType;
		Action->bTriggerWhenPaused = bTriggerWhenPaused;
		return Action;
	}

	void Map(UInputMappingContext* Context, const UInputAction* Action, const FKey& Key)
	{
		Context->MapKey(Action, Key);
	}

	/** Maps a digital key onto one axis/direction of an Axis2D action. */
	void MapDirection(UInputMappingContext* Context, const UInputAction* Action, const FKey& Key, bool bNegate, bool bSwizzleToY)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, Key);
		if (bSwizzleToY)
		{
			UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Context);
			Swizzle->Order = EInputAxisSwizzle::YXZ;
			Mapping.Modifiers.Add(Swizzle);
		}
		if (bNegate)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Context));
		}
	}

	void MapStick(UInputMappingContext* Context, const UInputAction* Action, const FKey& Key, bool bNegateY)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, Key);
		Mapping.Modifiers.Add(NewObject<UInputModifierDeadZone>(Context)); // radial, 0.2 default
		if (bNegateY)
		{
			UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(Context);
			Negate->bX = false;
			Negate->bZ = false;
			Mapping.Modifiers.Add(Negate);
		}
	}
}

UBFInputConfig* UBFInputConfig::CreateDefaultConfig(UObject* Outer)
{
	UBFInputConfig* Config = NewObject<UBFInputConfig>(Outer, TEXT("BFDefaultInputConfig"), RF_Transient);

	Config->Move = MakeAction(Config, TEXT("IA_Move"), EInputActionValueType::Axis2D, false);
	Config->LookMouse = MakeAction(Config, TEXT("IA_LookMouse"), EInputActionValueType::Axis2D, false);
	Config->LookGamepad = MakeAction(Config, TEXT("IA_LookGamepad"), EInputActionValueType::Axis2D, false);
	Config->Sprint = MakeAction(Config, TEXT("IA_Sprint"), EInputActionValueType::Boolean, false);
	Config->Crouch = MakeAction(Config, TEXT("IA_Crouch"), EInputActionValueType::Boolean, false);
	Config->Interact = MakeAction(Config, TEXT("IA_Interact"), EInputActionValueType::Boolean, false);
	Config->InspectBack = MakeAction(Config, TEXT("IA_InspectBack"), EInputActionValueType::Boolean, false);
	Config->Pause = MakeAction(Config, TEXT("IA_Pause"), EInputActionValueType::Boolean, true);
	Config->MenuUp = MakeAction(Config, TEXT("IA_MenuUp"), EInputActionValueType::Boolean, true);
	Config->MenuDown = MakeAction(Config, TEXT("IA_MenuDown"), EInputActionValueType::Boolean, true);
	Config->MenuLeft = MakeAction(Config, TEXT("IA_MenuLeft"), EInputActionValueType::Boolean, true);
	Config->MenuRight = MakeAction(Config, TEXT("IA_MenuRight"), EInputActionValueType::Boolean, true);
	Config->MenuConfirm = MakeAction(Config, TEXT("IA_MenuConfirm"), EInputActionValueType::Boolean, true);
	Config->MenuBack = MakeAction(Config, TEXT("IA_MenuBack"), EInputActionValueType::Boolean, true);

	// --- Gameplay context -------------------------------------------------------------------
	UInputMappingContext* Gameplay = NewObject<UInputMappingContext>(Config, TEXT("IMC_Gameplay"), RF_Transient);
	Config->GameplayContext = Gameplay;

	// WASD -> Move (X right, Y forward). Arrow keys mirror it for accessibility.
	MapDirection(Gameplay, Config->Move, EKeys::W, false, true);
	MapDirection(Gameplay, Config->Move, EKeys::S, true, true);
	MapDirection(Gameplay, Config->Move, EKeys::D, false, false);
	MapDirection(Gameplay, Config->Move, EKeys::A, true, false);
	MapDirection(Gameplay, Config->Move, EKeys::Up, false, true);
	MapDirection(Gameplay, Config->Move, EKeys::Down, true, true);
	MapDirection(Gameplay, Config->Move, EKeys::Right, false, false);
	MapDirection(Gameplay, Config->Move, EKeys::Left, true, false);
	MapStick(Gameplay, Config->Move, EKeys::Gamepad_Left2D, false);

	// Mouse Y is negated so positive = look up, matching the UE first-person template.
	{
		FEnhancedActionKeyMapping& Mapping = Gameplay->MapKey(Config->LookMouse, EKeys::Mouse2D);
		UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(Gameplay);
		Negate->bX = false;
		Negate->bZ = false;
		Mapping.Modifiers.Add(Negate);
	}
	MapStick(Gameplay, Config->LookGamepad, EKeys::Gamepad_Right2D, false);

	Map(Gameplay, Config->Sprint, EKeys::LeftShift);
	Map(Gameplay, Config->Sprint, EKeys::Gamepad_LeftThumbstick);
	Map(Gameplay, Config->Crouch, EKeys::LeftControl);
	Map(Gameplay, Config->Crouch, EKeys::C);
	Map(Gameplay, Config->Crouch, EKeys::Gamepad_RightThumbstick);
	Map(Gameplay, Config->Interact, EKeys::E);
	Map(Gameplay, Config->Interact, EKeys::Gamepad_FaceButton_Bottom);
	Map(Gameplay, Config->InspectBack, EKeys::RightMouseButton);
	Map(Gameplay, Config->InspectBack, EKeys::Q);
	Map(Gameplay, Config->InspectBack, EKeys::Gamepad_FaceButton_Right);
	// Escape also ends Play-In-Editor by default, so P is provided for testing in the editor.
	Map(Gameplay, Config->Pause, EKeys::Escape);
	Map(Gameplay, Config->Pause, EKeys::P);
	Map(Gameplay, Config->Pause, EKeys::Gamepad_Special_Right);

	// --- Menu context -----------------------------------------------------------------------
	UInputMappingContext* Menu = NewObject<UInputMappingContext>(Config, TEXT("IMC_Menu"), RF_Transient);
	Config->MenuContext = Menu;

	for (const FKey& Key : {EKeys::Up, EKeys::W, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_LeftStick_Up})
	{
		Map(Menu, Config->MenuUp, Key);
	}
	for (const FKey& Key : {EKeys::Down, EKeys::S, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_LeftStick_Down})
	{
		Map(Menu, Config->MenuDown, Key);
	}
	for (const FKey& Key : {EKeys::Left, EKeys::A, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_LeftStick_Left})
	{
		Map(Menu, Config->MenuLeft, Key);
	}
	for (const FKey& Key : {EKeys::Right, EKeys::D, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftStick_Right})
	{
		Map(Menu, Config->MenuRight, Key);
	}
	for (const FKey& Key : {EKeys::Enter, EKeys::SpaceBar, EKeys::E, EKeys::Gamepad_FaceButton_Bottom})
	{
		Map(Menu, Config->MenuConfirm, Key);
	}
	for (const FKey& Key : {EKeys::BackSpace, EKeys::Q, EKeys::Gamepad_FaceButton_Right})
	{
		Map(Menu, Config->MenuBack, Key);
	}
	Map(Menu, Config->Pause, EKeys::Escape);
	Map(Menu, Config->Pause, EKeys::P);
	Map(Menu, Config->Pause, EKeys::Gamepad_Special_Right);

	return Config;
}

bool UBFInputConfig::IsComplete() const
{
	return GameplayContext && MenuContext && Move && LookMouse && LookGamepad && Sprint && Crouch && Interact
		&& InspectBack && Pause && MenuUp && MenuDown && MenuLeft && MenuRight && MenuConfirm && MenuBack;
}
