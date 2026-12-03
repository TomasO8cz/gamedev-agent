#include "UI/BFHUD.h"

#include "Core/BFMessageSubsystem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Interaction/BFInspectable.h"
#include "Interaction/BFInspectionComponent.h"
#include "Interaction/BFInteractionComponent.h"
#include "Inventory/BFInventoryComponent.h"
#include "Logic/BFRadioMath.h"
#include "Logic/BFSettingsMath.h"
#include "Player/BFFlashlightComponent.h"
#include "Player/BFPlayerCharacter.h"
#include "Player/BFVitalsComponent.h"
#include "Radio/BFRadio.h"
#include "Radio/BFRadioOperatorComponent.h"
#include "Radio/BFRadioReceiverComponent.h"
#include "Radio/BFRadioSignalSubsystem.h"
#include "SaveSystem/BFSaveSubsystem.h"

#define LOCTEXT_NAMESPACE "BFHUD"

namespace
{
	const FLinearColor TextColor(0.85f, 0.85f, 0.80f, 1.0f);
	const FLinearColor DimColor(0.55f, 0.55f, 0.52f, 1.0f);
	const FLinearColor HighlightColor(0.95f, 0.30f, 0.20f, 1.0f); // signal red

	FName ItemBox(const TCHAR* Prefix, int32 Index)
	{
		return FName(*FString::Printf(TEXT("%s_%d"), Prefix, Index));
	}

	bool ParseItemBox(FName Box, FString& OutPrefix, int32& OutIndex)
	{
		FString Index;
		if (!Box.ToString().Split(TEXT("_"), &OutPrefix, &Index))
		{
			return false;
		}
		OutIndex = FCString::Atoi(*Index);
		return true;
	}
}

void ABFHUD::BeginPlay()
{
	Super::BeginPlay();
	if (UBFMessageSubsystem* Subsystem = GetWorld() ? GetWorld()->GetSubsystem<UBFMessageSubsystem>() : nullptr)
	{
		MessageHandle = Subsystem->OnMessagePosted.AddUObject(this, &ABFHUD::HandleMessagePosted);
	}
	if (ABFPlayerController* PC = Cast<ABFPlayerController>(GetOwningPlayerController()))
	{
		PauseMenuHandle = PC->OnPauseMenuChanged.AddUObject(this, &ABFHUD::SetPauseMenuOpen);
		MenuCommandHandle = PC->OnMenuCommand.AddUObject(this, &ABFHUD::HandleMenuCommand);
		UIModeHandle = PC->OnUIModeChanged.AddUObject(this, &ABFHUD::HandleUIModeChanged);
		SetPauseMenuOpen(PC->IsPauseMenuOpen());
		HandleUIModeChanged(PC->GetUIMode());
	}
}

void ABFHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBFMessageSubsystem* Subsystem = GetWorld() ? GetWorld()->GetSubsystem<UBFMessageSubsystem>() : nullptr)
	{
		Subsystem->OnMessagePosted.Remove(MessageHandle);
	}
	if (ABFPlayerController* PC = Cast<ABFPlayerController>(GetOwningPlayerController()))
	{
		PC->OnPauseMenuChanged.Remove(PauseMenuHandle);
		PC->OnMenuCommand.Remove(MenuCommandHandle);
		PC->OnUIModeChanged.Remove(UIModeHandle);
	}
	Super::EndPlay(EndPlayReason);
}

double ABFHUD::Now() const
{
	// Real time keeps messages ticking while the game is paused.
	return GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.0;
}

bool ABFHUD::IsUsingGamepad() const
{
	const ABFPlayerController* PC = Cast<ABFPlayerController>(GetOwningPlayerController());
	return PC && PC->IsUsingGamepad();
}

void ABFHUD::HandleMessagePosted(const FText& Message, float Duration)
{
	FActiveMessage& Entry = Messages.AddDefaulted_GetRef();
	Entry.Text = Message;
	Entry.ExpireTime = Now() + Duration;
	if (Messages.Num() > 4)
	{
		Messages.RemoveAt(0);
	}
}

void ABFHUD::DrawCenteredText(const FString& Text, float CenterX, float Y, const FLinearColor& Color, UFont* Font, float Scale)
{
	float Width = 0.0f;
	float Height = 0.0f;
	GetTextSize(Text, Width, Height, Font, Scale);
	DrawText(Text, Color, CenterX - Width * 0.5f, Y, Font, Scale);
}

void ABFHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !GEngine)
	{
		return;
	}
	const float Scale = FMath::Max(0.5f, Canvas->ClipY / 1080.0f);

	if (bPauseMenuOpen)
	{
		DrawPauseMenu(Scale);
		return;
	}

	if (bInventoryOpen)
	{
		DrawInventory(Scale);
		DrawMessages(Scale);
		return;
	}

	const ABFPlayerCharacter* Character = GetCharacter();
	if (Character && Character->GetInspection() && Character->GetInspection()->IsInspecting())
	{
		DrawInspection(Scale);
	}
	else
	{
		DrawCrosshairAndPrompt(Scale);
		DrawRadioPanel(Scale);
	}
	DrawStatus(Scale);
	DrawMessages(Scale);
}

ABFPlayerCharacter* ABFHUD::GetCharacter() const
{
	return Cast<ABFPlayerCharacter>(GetOwningPawn());
}

void ABFHUD::DrawCrosshairAndPrompt(float Scale)
{
	const ABFPlayerCharacter* Character = Cast<ABFPlayerCharacter>(GetOwningPawn());
	const UBFInteractionComponent* Interaction = Character ? Character->GetInteraction() : nullptr;
	const FText Prompt = Interaction ? Interaction->GetFocusPrompt() : FText::GetEmpty();
	const bool bFocused = !Prompt.IsEmpty();

	const float CenterX = Canvas->ClipX * 0.5f;
	const float CenterY = Canvas->ClipY * 0.5f;

	// A tiny dot; slightly larger and fully opaque when something can be used.
	const float Size = (bFocused ? 5.0f : 3.0f) * Scale;
	const float Opacity = bFocused ? 0.9f : IdleCrosshairOpacity;
	if (Opacity > 0.0f)
	{
		DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, Opacity), CenterX - Size * 0.5f, CenterY - Size * 0.5f, Size, Size);
	}

	if (bFocused)
	{
		const FString Glyph = IsUsingGamepad() ? TEXT("[A]") : TEXT("[E]");
		DrawCenteredText(FString::Printf(TEXT("%s  %s"), *Glyph, *Prompt.ToString()), CenterX, CenterY + 28.0f * Scale,
			TextColor, GEngine->GetMediumFont(), Scale);
	}
}

void ABFHUD::DrawInspection(float Scale)
{
	const ABFPlayerCharacter* Character = Cast<ABFPlayerCharacter>(GetOwningPawn());
	const UBFInspectionComponent* Inspection = Character ? Character->GetInspection() : nullptr;
	const AActor* Target = Inspection ? Inspection->GetInspectedActor() : nullptr;
	if (!Target || !Target->Implements<UBFInspectable>())
	{
		return;
	}

	const float CenterX = Canvas->ClipX * 0.5f;
	UFont* Large = GEngine->GetLargeFont();
	UFont* Medium = GEngine->GetMediumFont();

	DrawCenteredText(IBFInspectable::Execute_GetInspectionTitle(Target).ToString(), CenterX, Canvas->ClipY * 0.08f, TextColor, Large, Scale);

	// Description: one line per paragraph, under the object.
	TArray<FString> Lines;
	IBFInspectable::Execute_GetInspectionDescription(Target).ToString().ParseIntoArrayLines(Lines);
	float Y = Canvas->ClipY * 0.72f;
	for (const FString& Line : Lines)
	{
		DrawCenteredText(Line, CenterX, Y, DimColor, Medium, Scale);
		Y += 26.0f * Scale;
	}

	const bool bPad = IsUsingGamepad();
	const FString Hints = Inspection->CanTakeInspected()
		? FString::Printf(TEXT("%s Take     %s Put back     %s Rotate"), bPad ? TEXT("[A]") : TEXT("[E]"), bPad ? TEXT("[B]") : TEXT("[RMB/Q]"), bPad ? TEXT("[R]") : TEXT("[Mouse]"))
		: FString::Printf(TEXT("%s Put back     %s Rotate"), bPad ? TEXT("[B]") : TEXT("[RMB/Q]"), bPad ? TEXT("[R]") : TEXT("[Mouse]"));
	DrawCenteredText(Hints, CenterX, Canvas->ClipY * 0.90f, TextColor, Medium, Scale);
}

void ABFHUD::DrawMessages(float Scale)
{
	const double Time = Now();
	Messages.RemoveAll([Time](const FActiveMessage& Message) { return Message.ExpireTime <= Time; });

	float Y = Canvas->ClipY * 0.80f;
	for (const FActiveMessage& Message : Messages)
	{
		const float Remaining = static_cast<float>(Message.ExpireTime - Time);
		FLinearColor Color = TextColor;
		Color.A = FMath::Clamp(Remaining / 0.5f, 0.0f, 1.0f); // fade out over the last half second
		DrawCenteredText(Message.Text.ToString(), Canvas->ClipX * 0.5f, Y, Color, GEngine->GetMediumFont(), Scale);
		Y += 28.0f * Scale;
	}
}

void ABFHUD::DrawPauseMenu(float Scale)
{
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f), 0.0f, 0.0f, Canvas->ClipX, Canvas->ClipY);

	UFont* Large = GEngine->GetLargeFont();
	UFont* Medium = GEngine->GetMediumFont();
	const float CenterX = Canvas->ClipX * 0.5f;
	const float RowHeight = 44.0f * Scale;
	const float RowWidth = 640.0f * Scale;
	const float Left = CenterX - RowWidth * 0.5f;

	DrawCenteredText(PauseMenu.GetTitle().ToString(), CenterX, Canvas->ClipY * 0.18f, TextColor, Large, Scale * 1.5f);

	const TArray<FBFMenuItemView> View = PauseMenu.BuildView();
	float Y = Canvas->ClipY * 0.30f;
	for (int32 Index = 0; Index < View.Num(); ++Index)
	{
		const FBFMenuItemView& Item = View[Index];
		const bool bSelected = Index == PauseMenu.GetSelectedIndex();
		const FLinearColor Color = bSelected ? HighlightColor : TextColor;

		if (bSelected)
		{
			DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.06f), Left, Y - 6.0f * Scale, RowWidth, RowHeight - 4.0f * Scale);
		}
		AddHitBox(FVector2D(Left, Y - 6.0f * Scale), FVector2D(RowWidth, RowHeight - 4.0f * Scale), ItemBox(TEXT("Item"), Index), false, 0);

		if (Item.Value.IsEmpty())
		{
			DrawCenteredText(Item.Label.ToString(), CenterX, Y, Color, Medium, Scale);
		}
		else
		{
			DrawText(Item.Label.ToString(), Color, Left + 16.0f * Scale, Y, Medium, Scale);

			const FString ValueText = FString::Printf(TEXT("<  %s  >"), *Item.Value.ToString());
			float W = 0.0f;
			float H = 0.0f;
			GetTextSize(ValueText, W, H, Medium, Scale);
			const float ValueX = Left + RowWidth - 16.0f * Scale - W;
			DrawText(ValueText, Color, ValueX, Y, Medium, Scale);

			if (Item.bAdjustable)
			{
				// Higher priority than the row so clicking an arrow adjusts instead of confirming.
				const FVector2D ArrowSize(28.0f * Scale, RowHeight - 4.0f * Scale);
				AddHitBox(FVector2D(ValueX - 6.0f * Scale, Y - 6.0f * Scale), ArrowSize, ItemBox(TEXT("Dec"), Index), true, 1);
				AddHitBox(FVector2D(ValueX + W - 22.0f * Scale, Y - 6.0f * Scale), ArrowSize, ItemBox(TEXT("Inc"), Index), true, 1);
			}
		}
		Y += RowHeight;
	}

	const FString Hint = IsUsingGamepad()
		? TEXT("[D-Pad] Select     [Left/Right] Change     [A] Confirm     [B] Back")
		: TEXT("[W/S] Select     [A/D] Change     [Enter/E] Confirm     [Q/Backspace] Back     [Esc/P] Resume");
	DrawCenteredText(Hint, CenterX, Canvas->ClipY * 0.92f, DimColor, Medium, Scale * 0.9f);
}

void ABFHUD::NotifyHitBoxBeginCursorOver(FName BoxName)
{
	FString Prefix;
	int32 Index = 0;
	if (bPauseMenuOpen && ParseItemBox(BoxName, Prefix, Index))
	{
		PauseMenu.SetSelectedIndex(Index);
	}
	else if (bInventoryOpen && ParseItemBox(BoxName, Prefix, Index) && Prefix == TEXT("Inv"))
	{
		InventoryIndex = Index;
	}
}

void ABFHUD::NotifyHitBoxClick(FName BoxName)
{
	FString Prefix;
	int32 Index = 0;
	if (bInventoryOpen && ParseItemBox(BoxName, Prefix, Index) && Prefix == TEXT("Inv"))
	{
		InventoryIndex = Index;
		HandleInventoryCommand(EBFMenuCommand::Confirm);
		return;
	}
	if (!bPauseMenuOpen || !ParseItemBox(BoxName, Prefix, Index))
	{
		return;
	}
	PauseMenu.SetSelectedIndex(Index);
	if (Prefix == TEXT("Dec"))
	{
		PauseMenu.Adjust(-1);
	}
	else if (Prefix == TEXT("Inc"))
	{
		PauseMenu.Adjust(+1);
	}
	else
	{
		ExecuteMenuResult(PauseMenu.Confirm());
	}
}

void ABFHUD::SetPauseMenuOpen(bool bOpen)
{
	if (!bOpen && bPauseMenuOpen && PauseMenu.GetPage() == EBFMenuPage::Settings)
	{
		PauseMenu.Back(); // closing straight from Settings (Esc/Start) must still save
	}
	bPauseMenuOpen = bOpen;
	if (bOpen)
	{
		PauseMenu.Open();
	}
}

void ABFHUD::HandleUIModeChanged(EBFUIMode Mode)
{
	const bool bWasOpen = bInventoryOpen;
	bInventoryOpen = Mode == EBFUIMode::Inventory;
	if (bInventoryOpen && !bWasOpen)
	{
		InventoryIndex = 0;
	}
}

void ABFHUD::HandleMenuCommand(EBFMenuCommand Command)
{
	if (bInventoryOpen)
	{
		HandleInventoryCommand(Command);
		return;
	}
	if (!bPauseMenuOpen)
	{
		return;
	}
	switch (Command)
	{
	case EBFMenuCommand::Up:      PauseMenu.Navigate(-1); break;
	case EBFMenuCommand::Down:    PauseMenu.Navigate(+1); break;
	case EBFMenuCommand::Left:    PauseMenu.Adjust(-1); break;
	case EBFMenuCommand::Right:   PauseMenu.Adjust(+1); break;
	case EBFMenuCommand::Confirm: ExecuteMenuResult(PauseMenu.Confirm()); break;
	case EBFMenuCommand::Back:    ExecuteMenuResult(PauseMenu.Back()); break;
	default:                      break;
	}
}

void ABFHUD::ExecuteMenuResult(EBFMenuResult Result)
{
	ABFPlayerController* PC = Cast<ABFPlayerController>(GetOwningPlayerController());
	if (!PC)
	{
		return;
	}
	switch (Result)
	{
	case EBFMenuResult::Resume:        PC->ClosePauseMenu(); break;
	case EBFMenuResult::QuitToDesktop: PC->QuitToDesktop(); break;
	case EBFMenuResult::SaveGame:
		if (UBFSaveSubsystem* Saves = GetGameInstance() ? GetGameInstance()->GetSubsystem<UBFSaveSubsystem>() : nullptr)
		{
			Saves->SaveGame(UBFSaveSubsystem::QuickSlot);
		}
		break;
	case EBFMenuResult::LoadGame:
		if (UBFSaveSubsystem* Saves = GetGameInstance() ? GetGameInstance()->GetSubsystem<UBFSaveSubsystem>() : nullptr)
		{
			if (Saves->DoesSaveExist(UBFSaveSubsystem::QuickSlot))
			{
				PC->ClosePauseMenu(); // unpause before the level reloads (or the in-place restore)
				Saves->LoadGame(UBFSaveSubsystem::QuickSlot);
			}
			else
			{
				UBFMessageSubsystem::Post(this, LOCTEXT("NoSave", "There is no saved game."), 2.0f);
			}
		}
		break;
	default:                           break;
	}
}

// --- Radio ----------------------------------------------------------------------------------------

FString ABFHUD::GarbleText(const FString& Text, float Intelligibility, int32 Seed)
{
	if (Intelligibility >= 0.999f)
	{
		return Text;
	}
	static const TCHAR Noise[] = TEXT("#%*/-~");
	FString Result = Text;
	for (int32 Index = 0; Index < Result.Len(); ++Index)
	{
		if (FChar::IsWhitespace(Result[Index]))
		{
			continue;
		}
		const float Roll = FMath::Frac(FMath::Sin(static_cast<float>(Index) * 12.9898f + static_cast<float>(Seed) * 78.233f) * 43758.5453f);
		if (Roll > Intelligibility)
		{
			Result[Index] = Noise[(Index + Seed) % 6];
		}
	}
	return Result;
}

void ABFHUD::DrawRadioPanel(float Scale)
{
	const ABFPlayerCharacter* Character = GetCharacter();
	const UBFRadioOperatorComponent* Operator = Character ? Character->GetRadioOperator() : nullptr;
	const UBFRadioReceiverComponent* Receiver = Operator ? Operator->GetActiveReceiver() : nullptr;
	if (!Receiver)
	{
		return;
	}
	const bool bStation = Operator->IsOperating();
	const bool bPad = IsUsingGamepad();
	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();

	const float Width = 460.0f * Scale;
	const float Height = 190.0f * Scale;
	const float Left = 32.0f * Scale;
	const float Top = Canvas->ClipY - Height - 32.0f * Scale;
	const float Pad = 12.0f * Scale;
	DrawRect(FLinearColor(0.02f, 0.02f, 0.02f, 0.72f), Left, Top, Width, Height);

	const FBFRadioReception& Reception = Receiver->GetReception();
	const FString Title = bStation ? TEXT("STATION RECEIVER") : TEXT("HANDHELD RADIO");
	DrawText(Receiver->IsPoweredOn() ? Title : Title + TEXT("  (OFF)"), DimColor, Left + Pad, Top + Pad, Small, Scale);
	if (!Receiver->IsPoweredOn())
	{
		DrawText(bPad ? TEXT("[Y] Power on     [B] Step away") : TEXT("[R] Power on     [E/Q] Step away"), DimColor, Left + Pad, Top + Height - 26.0f * Scale, Small, Scale);
		return;
	}

	// Frequency readout and band needle.
	const FString FrequencyText = FString::Printf(TEXT("%.2f MHz"), Receiver->GetFrequency());
	DrawText(FrequencyText, HighlightColor, Left + Pad, Top + 30.0f * Scale, GEngine->GetLargeFont(), Scale);
	const BFLogic::Radio::FBand Band;
	const float BandLeft = Left + Pad;
	const float BandWidth = Width - 2.0f * Pad;
	const float BandY = Top + 70.0f * Scale;
	DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.25f), BandLeft, BandY, BandWidth, 2.0f * Scale);
	for (int32 Mark = 88; Mark <= 108; Mark += 4)
	{
		const float X = BandLeft + BandWidth * (static_cast<float>(Mark) - Band.Min) / (Band.Max - Band.Min);
		DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.35f), X, BandY - 4.0f * Scale, 1.0f, 10.0f * Scale);
	}
	const float NeedleX = BandLeft + BandWidth * (Receiver->GetFrequency() - Band.Min) / (Band.Max - Band.Min);
	DrawRect(HighlightColor, NeedleX - 1.0f * Scale, BandY - 8.0f * Scale, 2.0f * Scale, 18.0f * Scale);

	// Strength bars (5) and interference.
	const float BarsLeft = Left + Width - Pad - 5.0f * 14.0f * Scale;
	for (int32 Bar = 0; Bar < 5; ++Bar)
	{
		const bool bLit = Reception.Strength > (static_cast<float>(Bar) + 0.5f) / 5.0f;
		const float BarHeight = (6.0f + 5.0f * static_cast<float>(Bar)) * Scale;
		DrawRect(bLit ? (Reception.bLocked ? HighlightColor : TextColor) : FLinearColor(1.0f, 1.0f, 1.0f, 0.12f),
			BarsLeft + static_cast<float>(Bar) * 14.0f * Scale, Top + 54.0f * Scale - BarHeight, 10.0f * Scale, BarHeight);
	}
	if (Reception.Interference > 0.3f)
	{
		DrawText(TEXT("INTERFERENCE"), HighlightColor, BarsLeft - 4.0f * Scale, Top + 12.0f * Scale, Small, Scale * 0.9f);
	}

	// What is heard.
	FString Label;
	if (Reception.Strength <= 0.0f || Reception.SignalId.IsNone())
	{
		Label = TEXT("- static -");
	}
	else
	{
		Label = Reception.DisplayName.ToString();
		if (!Reception.bDiscovered && Reception.bLocked)
		{
			Label += FString::Printf(TEXT("   logging %d%%"), FMath::RoundToInt(Receiver->GetDiscoveryProgress() * 100.0f));
		}
	}
	DrawText(Label, TextColor, Left + Pad, Top + 86.0f * Scale, Medium, Scale);

	// Subtitle: the tape if one is playing, otherwise the live signal garbled by its strength.
	const int32 Seed = static_cast<int32>(Now() * 4.0);
	FString Subtitle;
	if (Receiver->IsPlayingBack())
	{
		const UBFRadioSignalSubsystem* Signals = UBFRadioSignalSubsystem::Get(this);
		const FString TapeName = Signals ? Signals->GetDisplayName(Receiver->GetPlaybackSignal()).ToString() : FString();
		Subtitle = FString::Printf(TEXT("TAPE > %s: %s"), *TapeName, *Receiver->GetPlaybackSubtitle().ToString());
	}
	else if (!Reception.Subtitle.IsEmpty() && Reception.Strength > 0.0f)
	{
		Subtitle = GarbleText(Reception.Subtitle.ToString(), BFLogic::Radio::Intelligibility(Reception.Strength), Seed);
	}
	TArray<FString> Lines;
	Subtitle.ParseIntoArrayLines(Lines);
	float Y = Top + 112.0f * Scale;
	for (int32 Line = 0; Line < Lines.Num() && Line < 2; ++Line)
	{
		DrawText(Lines[Line], DimColor, Left + Pad, Y, Small, Scale);
		Y += 18.0f * Scale;
	}

	// Controls for what is possible right now.
	TArray<FString> Hints;
	Hints.Add(bPad ? TEXT("[D-Pad L/R] Tune") : TEXT("[Wheel / [ ]] Tune"));
	if (Reception.bCanRespond)
	{
		Hints.Add(FString::Printf(TEXT("%s %s"), bPad ? TEXT("[RB]") : TEXT("[T]"), *Reception.ResponsePrompt.ToString()));
	}
	if (bStation)
	{
		Hints.Add(bPad ? TEXT("[RT] Tape") : TEXT("[X] Tape"));
		Hints.Add(bPad ? TEXT("[B] Step away") : TEXT("[E/Q] Step away"));
	}
	else if (Reception.bHasSource && Reception.bLocked)
	{
		Hints.Add(FString::Printf(TEXT("%s Bearing %d/2"), bPad ? TEXT("[X]") : TEXT("[G]"), Operator->GetBearings().Num() + 1));
	}
	DrawText(FString::Join(Hints, TEXT("    ")), TextColor, Left + Pad, Top + Height - 26.0f * Scale, Small, Scale);
}

// --- Status (flashlight, health) ----------------------------------------------------------------

void ABFHUD::DrawStatus(float Scale)
{
	const ABFPlayerCharacter* Character = GetCharacter();
	if (!Character)
	{
		return;
	}
	UFont* Small = GEngine->GetSmallFont();
	const float Right = Canvas->ClipX - 32.0f * Scale;
	float Y = Canvas->ClipY - 60.0f * Scale;

	if (const UBFFlashlightComponent* Light = Character->GetFlashlight(); Light && Light->HasFlashlight())
	{
		const float Charge = Light->GetCharge();
		const bool bBlinkOff = Light->IsLow() && FMath::Frac(Now() * 2.0) < 0.5;
		const FLinearColor Color = Light->IsLow() ? HighlightColor : TextColor;
		const float CellWidth = 14.0f * Scale;
		const float CellsLeft = Right - 5.0f * (CellWidth + 3.0f * Scale);
		for (int32 Cell = 0; Cell < 5; ++Cell)
		{
			const bool bLit = Charge > (static_cast<float>(Cell) + 0.01f) / 5.0f && !(Cell == 0 && bBlinkOff);
			DrawRect(bLit ? Color : FLinearColor(1.0f, 1.0f, 1.0f, 0.12f), CellsLeft + static_cast<float>(Cell) * (CellWidth + 3.0f * Scale), Y, CellWidth, 10.0f * Scale);
		}
		FString Label = FString::Printf(TEXT("LIGHT %s  %d%%"), Light->IsOn() ? *FString::ChrN(Light->GetBrightnessLevel() + 1, TEXT('|')) : TEXT("off"),
			FMath::RoundToInt(Charge * 100.0f));
		if (Light->IsCranking())
		{
			Label = TEXT("CRANKING  ") + Label;
		}
		float W = 0.0f;
		float H = 0.0f;
		GetTextSize(Label, W, H, Small, Scale);
		DrawText(Label, DimColor, CellsLeft - W - 10.0f * Scale, Y - 3.0f * Scale, Small, Scale);
		Y -= 24.0f * Scale;
	}

	if (const UBFVitalsComponent* Vitals = Character->GetVitals(); Vitals && Vitals->GetHealth() < Vitals->GetMaxHealth())
	{
		const FString Label = FString::Printf(TEXT("HEALTH %d"), FMath::RoundToInt(Vitals->GetHealth()));
		float W = 0.0f;
		float H = 0.0f;
		GetTextSize(Label, W, H, Small, Scale);
		DrawText(Label, Vitals->GetHealth() < 30.0f ? HighlightColor : DimColor, Right - W, Y - 3.0f * Scale, Small, Scale);
	}
}

// --- Inventory screen ---------------------------------------------------------------------------

TArray<FName> ABFHUD::GetInventoryEntries() const
{
	TArray<FName> Entries;
	const ABFPlayerCharacter* Character = GetCharacter();
	const UBFInventoryComponent* Inventory = Character ? Character->GetInventory() : nullptr;
	if (Inventory)
	{
		for (const FBFInventorySlot& Slot : Inventory->GetSlots())
		{
			Entries.Add(Slot.Item.ItemId);
		}
		for (const FBFInventorySlot& Slot : Inventory->GetKeyItems())
		{
			Entries.Add(Slot.Item.ItemId);
		}
	}
	return Entries;
}

FName ABFHUD::GetSelectedInventoryItem() const
{
	const TArray<FName> Entries = GetInventoryEntries();
	return Entries.IsValidIndex(InventoryIndex) ? Entries[InventoryIndex] : NAME_None;
}

void ABFHUD::HandleInventoryCommand(EBFMenuCommand Command)
{
	ABFPlayerController* PC = Cast<ABFPlayerController>(GetOwningPlayerController());
	ABFPlayerCharacter* Character = GetCharacter();
	UBFInventoryComponent* Inventory = Character ? Character->GetInventory() : nullptr;
	if (!PC || !Inventory)
	{
		return;
	}
	const int32 Count = GetInventoryEntries().Num();
	const FName Selected = GetSelectedInventoryItem();
	switch (Command)
	{
	case EBFMenuCommand::Up:
	case EBFMenuCommand::Left:
		InventoryIndex = BFLogic::WrapIndex(InventoryIndex - 1, Count);
		break;
	case EBFMenuCommand::Down:
	case EBFMenuCommand::Right:
		InventoryIndex = BFLogic::WrapIndex(InventoryIndex + 1, Count);
		break;
	case EBFMenuCommand::Confirm:
		if (!Selected.IsNone())
		{
			Inventory->UseItem(Selected); // posts its own message on failure
			InventoryIndex = BFLogic::WrapIndex(InventoryIndex, GetInventoryEntries().Num());
		}
		break;
	case EBFMenuCommand::Inspect:
		if (!Selected.IsNone())
		{
			PC->CloseInventory();
			Character->InspectInventoryItem(Selected);
		}
		break;
	case EBFMenuCommand::Back:
		PC->CloseInventory();
		break;
	}
}

void ABFHUD::DrawInventory(float Scale)
{
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), 0.0f, 0.0f, Canvas->ClipX, Canvas->ClipY);
	const ABFPlayerCharacter* Character = GetCharacter();
	const UBFInventoryComponent* Inventory = Character ? Character->GetInventory() : nullptr;
	if (!Inventory)
	{
		return;
	}
	UFont* Large = GEngine->GetLargeFont();
	UFont* Medium = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();
	const bool bPad = IsUsingGamepad();

	const float Left = Canvas->ClipX * 0.12f;
	const float ListWidth = 420.0f * Scale;
	const float RowHeight = 36.0f * Scale;
	float Y = Canvas->ClipY * 0.14f;
	DrawText(FString::Printf(TEXT("INVENTORY   %d / %d"), Inventory->GetSlots().Num(), Inventory->GetCapacity()), TextColor, Left, Y, Large, Scale);
	Y += 56.0f * Scale;

	const TArray<FName> Entries = GetInventoryEntries();
	if (Entries.Num() == 0)
	{
		DrawText(TEXT("Empty."), DimColor, Left, Y, Medium, Scale);
	}
	const int32 NumSlots = Inventory->GetSlots().Num();
	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		if (Index == NumSlots)
		{
			Y += 10.0f * Scale;
			DrawText(TEXT("KEY ITEMS"), DimColor, Left, Y, Small, Scale);
			Y += 24.0f * Scale;
		}
		const FBFInventorySlot& Slot = Index < NumSlots ? Inventory->GetSlots()[Index] : Inventory->GetKeyItems()[Index - NumSlots];
		const bool bSelected = Index == InventoryIndex;
		if (bSelected)
		{
			DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.06f), Left - 8.0f * Scale, Y - 4.0f * Scale, ListWidth, RowHeight - 4.0f * Scale);
		}
		AddHitBox(FVector2D(Left - 8.0f * Scale, Y - 4.0f * Scale), FVector2D(ListWidth, RowHeight - 4.0f * Scale), ItemBox(TEXT("Inv"), Index), false, 0);
		const FString Name = Slot.Quantity > 1 ? FString::Printf(TEXT("%s  x%d"), *Slot.Item.DisplayName.ToString(), Slot.Quantity) : Slot.Item.DisplayName.ToString();
		DrawText(Name, bSelected ? HighlightColor : TextColor, Left, Y, Medium, Scale);
		Y += RowHeight;
	}

	// Details of the selected item.
	const FBFItemData* Item = Inventory->FindItem(GetSelectedInventoryItem());
	const float DetailLeft = Left + ListWidth + 60.0f * Scale;
	float DetailY = Canvas->ClipY * 0.14f + 56.0f * Scale;
	if (Item)
	{
		DrawText(Item->DisplayName.ToString(), TextColor, DetailLeft, DetailY, Medium, Scale * 1.2f);
		DetailY += 40.0f * Scale;
		TArray<FString> Lines;
		Item->Description.ToString().ParseIntoArrayLines(Lines);
		for (const FString& Line : Lines)
		{
			DrawText(Line, DimColor, DetailLeft, DetailY, Small, Scale);
			DetailY += 20.0f * Scale;
		}
		FText Reason;
		if (Item->UseType != EBFItemUse::None && !Inventory->CanUseItem(Item->ItemId, Reason) && !Reason.IsEmpty())
		{
			DetailY += 10.0f * Scale;
			DrawText(Reason.ToString(), HighlightColor, DetailLeft, DetailY, Small, Scale);
		}
	}

	const FString Hint = bPad
		? TEXT("[D-Pad] Select     [A] Use     [Y] Inspect     [B / Select] Close")
		: TEXT("[W/S] Select     [E/Enter] Use     [F] Inspect     [Q/Tab] Close");
	DrawCenteredText(Hint, Canvas->ClipX * 0.5f, Canvas->ClipY * 0.92f, DimColor, Medium, Scale * 0.9f);
}

#undef LOCTEXT_NAMESPACE
