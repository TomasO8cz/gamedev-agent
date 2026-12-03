#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Player/BFPlayerController.h"
#include "UI/BFPauseMenu.h"
#include "BFHUD.generated.h"

/**
 * Prototype HUD drawn on the canvas, so it needs no widget assets:
 * minimal crosshair, interaction prompt, inspection overlay, short messages and the pause menu.
 * Prompt 5 replaces it with UMG/CommonUI widgets; the menu model (FBFPauseMenu) carries over.
 */
UCLASS()
class BLACKFREQUENCY_API ABFHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
	virtual void NotifyHitBoxClick(FName BoxName) override;
	virtual void NotifyHitBoxBeginCursorOver(FName BoxName) override;

	/** Bound to ABFPlayerController::OnPauseMenuChanged. */
	void SetPauseMenuOpen(bool bOpen);

	/** Bound to ABFPlayerController::OnMenuCommand. */
	void HandleMenuCommand(EBFMenuCommand Command);

	/** Crosshair opacity when nothing is focused (0 hides it). */
	UPROPERTY(EditAnywhere, Category = "BlackFrequency|HUD", meta = (ClampMin = "0", ClampMax = "1"))
	float IdleCrosshairOpacity = 0.35f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	struct FActiveMessage
	{
		FText Text;
		double ExpireTime = 0.0;
	};

	void DrawCrosshairAndPrompt(float Scale);
	void DrawInspection(float Scale);
	void DrawMessages(float Scale);
	void DrawPauseMenu(float Scale);
	void DrawCenteredText(const FString& Text, float CenterX, float Y, const FLinearColor& Color, UFont* Font, float Scale);
	void HandleMessagePosted(const FText& Message, float Duration);
	void ExecuteMenuResult(EBFMenuResult Result);
	bool IsUsingGamepad() const;
	double Now() const;

	FBFPauseMenu PauseMenu;
	bool bPauseMenuOpen = false;
	TArray<FActiveMessage> Messages;
	FDelegateHandle MessageHandle;
	FDelegateHandle PauseMenuHandle;
	FDelegateHandle MenuCommandHandle;
};
