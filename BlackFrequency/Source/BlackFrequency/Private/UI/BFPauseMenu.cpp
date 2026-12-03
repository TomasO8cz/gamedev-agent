#include "UI/BFPauseMenu.h"

#include "Core/BFGameUserSettings.h"
#include "Logic/BFSettingsMath.h"

#define LOCTEXT_NAMESPACE "BFPauseMenu"

void FBFPauseMenu::Open()
{
	Page = EBFMenuPage::Main;
	SelectedIndex = 0;
}

TArray<FBFPauseMenu::EItem> FBFPauseMenu::GetItems() const
{
	if (Page == EBFMenuPage::Main)
	{
		return {EItem::Resume, EItem::SaveGame, EItem::LoadGame, EItem::OpenSettings, EItem::Quit};
	}
	return {EItem::MouseSensitivity, EItem::GamepadSensitivity, EItem::InvertLookY, EItem::HeadBob,
		EItem::FieldOfView, EItem::CrouchMode, EItem::WindowMode, EItem::VSync, EItem::ResetDefaults, EItem::BackToMain};
}

void FBFPauseMenu::SetPage(EBFMenuPage NewPage)
{
	Page = NewPage;
	SelectedIndex = 0;
}

void FBFPauseMenu::Navigate(int32 Direction)
{
	SelectedIndex = BFLogic::WrapIndex(SelectedIndex + Direction, GetItems().Num());
}

void FBFPauseMenu::SetSelectedIndex(int32 Index)
{
	SelectedIndex = BFLogic::WrapIndex(Index, GetItems().Num());
}

void FBFPauseMenu::Adjust(int32 Direction)
{
	const TArray<EItem> Items = GetItems();
	if (Items.IsValidIndex(SelectedIndex) && IsAdjustable(Items[SelectedIndex]))
	{
		AdjustItem(Items[SelectedIndex], Direction);
	}
}

EBFMenuResult FBFPauseMenu::Confirm()
{
	const TArray<EItem> Items = GetItems();
	if (!Items.IsValidIndex(SelectedIndex))
	{
		return EBFMenuResult::None;
	}

	switch (const EItem Item = Items[SelectedIndex])
	{
	case EItem::Resume:
		return EBFMenuResult::Resume;
	case EItem::SaveGame:
		return EBFMenuResult::SaveGame;
	case EItem::LoadGame:
		return EBFMenuResult::LoadGame;
	case EItem::OpenSettings:
		SetPage(EBFMenuPage::Settings);
		return EBFMenuResult::None;
	case EItem::Quit:
		return EBFMenuResult::QuitToDesktop;
	case EItem::ResetDefaults:
		if (UBFGameUserSettings* Settings = UBFGameUserSettings::Get())
		{
			Settings->SetToDefaults();
			Settings->ApplySettings(false);
		}
		return EBFMenuResult::None;
	case EItem::BackToMain:
		return Back();
	default:
		// Confirm on a value item steps it forward (toggles booleans).
		AdjustItem(Item, +1);
		return EBFMenuResult::None;
	}
}

EBFMenuResult FBFPauseMenu::Back()
{
	if (Page == EBFMenuPage::Settings)
	{
		SaveSettings();
		SetPage(EBFMenuPage::Main);
		SelectedIndex = 1; // back on "Settings"
		return EBFMenuResult::None;
	}
	return EBFMenuResult::Resume;
}

void FBFPauseMenu::SaveSettings()
{
	if (UBFGameUserSettings* Settings = UBFGameUserSettings::Get())
	{
		Settings->SaveSettings();
	}
}

bool FBFPauseMenu::IsAdjustable(EItem Item) const
{
	switch (Item)
	{
	case EItem::MouseSensitivity:
	case EItem::GamepadSensitivity:
	case EItem::InvertLookY:
	case EItem::HeadBob:
	case EItem::FieldOfView:
	case EItem::CrouchMode:
	case EItem::WindowMode:
	case EItem::VSync:
		return true;
	default:
		return false;
	}
}

void FBFPauseMenu::AdjustItem(EItem Item, int32 Direction)
{
	UBFGameUserSettings* S = UBFGameUserSettings::Get();
	if (!S || Direction == 0)
	{
		return;
	}
	namespace R = BFLogic::Settings;

	switch (Item)
	{
	case EItem::MouseSensitivity:   S->SetMouseSensitivity(R::MouseSensitivity.StepValue(S->GetMouseSensitivity(), Direction)); break;
	case EItem::GamepadSensitivity: S->SetGamepadSensitivity(R::GamepadSensitivity.StepValue(S->GetGamepadSensitivity(), Direction)); break;
	case EItem::HeadBob:            S->SetHeadBobIntensity(R::HeadBobIntensity.StepValue(S->GetHeadBobIntensity(), Direction)); break;
	case EItem::FieldOfView:        S->SetFieldOfView(R::FieldOfView.StepValue(S->GetFieldOfView(), Direction)); break;
	case EItem::InvertLookY:        S->SetInvertLookY(!S->GetInvertLookY()); break;
	case EItem::CrouchMode:         S->SetToggleCrouch(!S->GetToggleCrouch()); break;
	case EItem::VSync:
		S->SetVSyncEnabled(!S->IsVSyncEnabled());
		S->ApplySettings(false);
		break;
	case EItem::WindowMode:
	{
		const int32 Mode = BFLogic::WrapIndex(static_cast<int32>(S->GetFullscreenMode()) + Direction, 3);
		S->SetFullscreenMode(static_cast<EWindowMode::Type>(Mode));
		S->ApplySettings(false);
		break;
	}
	default:
		break;
	}
}

FText FBFPauseMenu::GetTitle() const
{
	return Page == EBFMenuPage::Main ? LOCTEXT("Paused", "PAUSED") : LOCTEXT("Settings", "SETTINGS");
}

FText FBFPauseMenu::GetLabel(EItem Item) const
{
	switch (Item)
	{
	case EItem::Resume:             return LOCTEXT("Resume", "Resume");
	case EItem::SaveGame:           return LOCTEXT("SaveGame", "Save Game");
	case EItem::LoadGame:           return LOCTEXT("LoadGame", "Load Game");
	case EItem::OpenSettings:       return LOCTEXT("OpenSettings", "Settings");
	case EItem::Quit:               return LOCTEXT("Quit", "Quit to Desktop");
	case EItem::MouseSensitivity:   return LOCTEXT("MouseSens", "Mouse Sensitivity");
	case EItem::GamepadSensitivity: return LOCTEXT("PadSens", "Gamepad Sensitivity");
	case EItem::InvertLookY:        return LOCTEXT("InvertY", "Invert Look Y");
	case EItem::HeadBob:            return LOCTEXT("HeadBob", "Head Bob");
	case EItem::FieldOfView:        return LOCTEXT("Fov", "Field of View");
	case EItem::CrouchMode:         return LOCTEXT("CrouchMode", "Crouch");
	case EItem::WindowMode:         return LOCTEXT("WindowMode", "Display Mode");
	case EItem::VSync:              return LOCTEXT("VSync", "VSync");
	case EItem::ResetDefaults:      return LOCTEXT("Reset", "Reset to Defaults");
	case EItem::BackToMain:         return LOCTEXT("Back", "Back");
	default:                        return FText::GetEmpty();
	}
}

FText FBFPauseMenu::GetValue(EItem Item) const
{
	const UBFGameUserSettings* S = UBFGameUserSettings::Get();
	if (!S)
	{
		return FText::GetEmpty();
	}
	const FText On = LOCTEXT("On", "On");
	const FText Off = LOCTEXT("Off", "Off");

	FNumberFormattingOptions TwoDecimals;
	TwoDecimals.MinimumFractionalDigits = 2;
	TwoDecimals.MaximumFractionalDigits = 2;

	switch (Item)
	{
	case EItem::MouseSensitivity:   return FText::AsNumber(S->GetMouseSensitivity(), &TwoDecimals);
	case EItem::GamepadSensitivity: return FText::AsNumber(S->GetGamepadSensitivity(), &TwoDecimals);
	case EItem::InvertLookY:        return S->GetInvertLookY() ? On : Off;
	case EItem::HeadBob:            return FText::AsPercent(S->GetHeadBobIntensity());
	case EItem::FieldOfView:        return FText::AsNumber(FMath::RoundToInt(S->GetFieldOfView()));
	case EItem::CrouchMode:         return S->GetToggleCrouch() ? LOCTEXT("Toggle", "Toggle") : LOCTEXT("Hold", "Hold");
	case EItem::VSync:              return S->IsVSyncEnabled() ? On : Off;
	case EItem::WindowMode:
		switch (S->GetFullscreenMode())
		{
		case EWindowMode::Fullscreen:         return LOCTEXT("Fullscreen", "Fullscreen");
		case EWindowMode::WindowedFullscreen: return LOCTEXT("Borderless", "Borderless");
		default:                              return LOCTEXT("Windowed", "Windowed");
		}
	default:
		return FText::GetEmpty();
	}
}

TArray<FBFMenuItemView> FBFPauseMenu::BuildView() const
{
	TArray<FBFMenuItemView> View;
	for (const EItem Item : GetItems())
	{
		FBFMenuItemView& Entry = View.AddDefaulted_GetRef();
		Entry.Label = GetLabel(Item);
		Entry.Value = GetValue(Item);
		Entry.bAdjustable = IsAdjustable(Item);
	}
	return View;
}

#undef LOCTEXT_NAMESPACE
