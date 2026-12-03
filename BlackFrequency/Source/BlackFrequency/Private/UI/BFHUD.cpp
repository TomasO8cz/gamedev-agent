#include "UI/BFHUD.h"

#include "Core/BFMessageSubsystem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "Interaction/BFInspectable.h"
#include "Interaction/BFInspectionComponent.h"
#include "Interaction/BFInteractionComponent.h"
#include "Player/BFPlayerCharacter.h"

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
		SetPauseMenuOpen(PC->IsPauseMenuOpen());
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

	const ABFPlayerCharacter* Character = Cast<ABFPlayerCharacter>(GetOwningPawn());
	if (Character && Character->GetInspection() && Character->GetInspection()->IsInspecting())
	{
		DrawInspection(Scale);
	}
	else
	{
		DrawCrosshairAndPrompt(Scale);
	}
	DrawMessages(Scale);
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
}

void ABFHUD::NotifyHitBoxClick(FName BoxName)
{
	FString Prefix;
	int32 Index = 0;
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

void ABFHUD::HandleMenuCommand(EBFMenuCommand Command)
{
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
	default:                           break;
	}
}

#undef LOCTEXT_NAMESPACE
