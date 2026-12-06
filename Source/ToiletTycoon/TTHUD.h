#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "TTHUD.generated.h"

UCLASS()
class ATTHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
	virtual void NotifyHitBoxClick(FName BoxName) override;

	// Toggled by the Stats button or the X key.
	void ToggleStats() { bStatsVisible = !bStatsVisible; }

private:
	void Button(const FString& Label, const FName& Id, float X, float Y, float W, float H, bool bEnabled, FLinearColor TintOverride = FLinearColor(0, 0, 0, 0));
	void DrawStatusBar(float W, float H);
	void DrawNotifications(float W, float H);
	void DrawEventBanner(float W, float H);
	void DrawChallengeTracker(float W, float H);
	void DrawStatsPanel(float W, float H);
	void DrawActionBar(float W, float H);
	void DrawTitleScreen(float W, float H);
	void DrawCleaningBar(float W, float H);
	void DrawStallIndicators(float W, float H);
	void DrawSeasonIndicator(float W, float H);

	// Animation helpers
	float PulseAlpha(float Speed = 2.f) const;
	float SlideIn(float StartTime, float Duration) const;

	float AnimTime = 0.f; // accumulated time for animations
	bool bStatsVisible = false;
	// Prestige wipes the save, so it needs a confirming second click within 6s.
	float PrestigeArmTime = -1000.f;
	bool bPrestigeArmed() const { return AnimTime - PrestigeArmTime < 6.f; }
};
