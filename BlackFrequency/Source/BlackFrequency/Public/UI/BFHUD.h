#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Player/BFPlayerController.h"
#include "UI/BFPauseMenu.h"
#include "BFHUD.generated.h"

/**
 * Prototype HUD drawn on the canvas, so it needs no widget assets: minimal crosshair,
 * interaction prompt, inspection overlay, short messages, radio panel, flashlight battery,
 * inventory screen and the pause menu.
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

	/** Bound to ABFPlayerController::OnUIModeChanged. */
	void HandleUIModeChanged(EBFUIMode Mode);

	/** Replaces letters with noise; Intelligibility 1 = clean, 0 = unreadable. Deterministic per Seed. */
	static FString GarbleText(const FString& Text, float Intelligibility, int32 Seed);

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
	void DrawRadioPanel(float Scale);
	void DrawStatus(float Scale);
	void DrawInventory(float Scale);
	void HandleInventoryCommand(EBFMenuCommand Command);
	/** Item IDs in display order: slots, then the key pouch. */
	TArray<FName> GetInventoryEntries() const;
	FName GetSelectedInventoryItem() const;
	class ABFPlayerCharacter* GetCharacter() const;
	void DrawCenteredText(const FString& Text, float CenterX, float Y, const FLinearColor& Color, UFont* Font, float Scale);
	void HandleMessagePosted(const FText& Message, float Duration);
	void ExecuteMenuResult(EBFMenuResult Result);
	bool IsUsingGamepad() const;
	double Now() const;

	FBFPauseMenu PauseMenu;
	bool bPauseMenuOpen = false;
	bool bInventoryOpen = false;
	int32 InventoryIndex = 0;
	TArray<FActiveMessage> Messages;
	FDelegateHandle MessageHandle;
	FDelegateHandle PauseMenuHandle;
	FDelegateHandle MenuCommandHandle;
	FDelegateHandle UIModeHandle;
};
