#pragma once

#include "CoreMinimal.h"

enum class EBFMenuPage : uint8
{
	Main,
	Settings
};

/** What the owner of the menu must do after an input. */
enum class EBFMenuResult : uint8
{
	None,
	Resume,
	SaveGame,
	LoadGame,
	QuitToDesktop
};

struct FBFMenuItemView
{
	FText Label;
	/** Empty for plain buttons. */
	FText Value;
	/** Left/right (or the < > hit boxes) change this item. */
	bool bAdjustable = false;
};

/**
 * Prototype pause + settings menu, independent of how it is drawn. ABFHUD renders it on the
 * canvas; the final UMG/CommonUI menu (Prompt 5) can reuse the same model. Reads and writes
 * UBFGameUserSettings and saves when leaving the settings page.
 */
class BLACKFREQUENCY_API FBFPauseMenu
{
public:
	void Open();

	void Navigate(int32 Direction);
	void Adjust(int32 Direction);
	EBFMenuResult Confirm();
	EBFMenuResult Back();

	void SetSelectedIndex(int32 Index);
	int32 GetSelectedIndex() const { return SelectedIndex; }
	EBFMenuPage GetPage() const { return Page; }

	FText GetTitle() const;
	TArray<FBFMenuItemView> BuildView() const;

private:
	enum class EItem : uint8
	{
		Resume,
		SaveGame,
		LoadGame,
		OpenSettings,
		Quit,
		MouseSensitivity,
		GamepadSensitivity,
		InvertLookY,
		HeadBob,
		FieldOfView,
		CrouchMode,
		WindowMode,
		VSync,
		ResetDefaults,
		BackToMain
	};

	TArray<EItem> GetItems() const;
	FText GetLabel(EItem Item) const;
	FText GetValue(EItem Item) const;
	bool IsAdjustable(EItem Item) const;
	void AdjustItem(EItem Item, int32 Direction);
	void SetPage(EBFMenuPage NewPage);
	void SaveSettings();

	EBFMenuPage Page = EBFMenuPage::Main;
	int32 SelectedIndex = 0;
};
