#include "TTHUD.h"
#include "TTGameMode.h"
#include "TTPlayer.h"
#include "TTStall.h"
#include "TTTypes.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"

static FLinearColor SRGB(int32 R, int32 G, int32 B, int32 A = 255) { return FLinearColor::FromSRGBColor(FColor((uint8)R, (uint8)G, (uint8)B, (uint8)A)); }

// ---- Helpers ----
float ATTHUD::PulseAlpha(float Speed) const
{
	return 0.5f + 0.5f * FMath::Sin(AnimTime * Speed);
}

float ATTHUD::SlideIn(float StartTime, float Duration) const
{
	const float T = (AnimTime - StartTime) / Duration;
	return FMath::Clamp(T, 0.f, 1.f);
}

// ---- Button with enhanced styling ----
void ATTHUD::Button(const FString& Label, const FName& Id, float X, float Y, float W, float H, bool bEnabled, FLinearColor TintOverride /*= FLinearColor(0,0,0,0)*/)
{
	FLinearColor Base;
	if (TintOverride.A > 0.f) Base = TintOverride;
	else
	{
		Base = SRGB(247, 148, 29);
		if (Id == "Build") Base = SRGB(52, 168, 83);
		else if (Id == "Hire") Base = SRGB(41, 121, 226);
		else if (Id == "Upgrade") Base = SRGB(142, 84, 214);
		else if (Id == "Start") Base = SRGB(52, 168, 83);
		else if (Id == "Market") Base = SRGB(255, 100, 50);
		else if (Id == "Prestige") Base = SRGB(255, 215, 0);
		else if (Id == "Stats") Base = SRGB(80, 140, 200);
		else if (Id == "FeeUp" || Id == "FeeDown") Base = SRGB(180, 140, 60);
	}
	if (!bEnabled) Base = SRGB(100, 106, 118);

	// Animated glow when affordable
	const float Glow = bEnabled ? PulseAlpha(3.f) * 0.15f : 0.f;

	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.3f), X + 3.f, Y + 5.f, W, H);      // shadow
	DrawRect(Base * (0.5f + Glow), X, Y + 4.f, W, H);                           // dark base
	DrawRect(Base, X, Y, W, H - 2.f);
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.22f + Glow), X + 2.f, Y + 2.f, W - 4.f, (H - 4.f) * 0.4f);  // highlight

	// Border
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.12f), X, Y, W, 2.f);       // top edge
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.15f), X, Y + H - 2.f, W, 2.f); // bottom edge

	UFont* Font = GEngine->GetLargeFont();
	float TW = 0.f, TH = 0.f;
	const float FontSize = FMath::Min(0.9f, W / 180.f * 0.9f);
	GetTextSize(Label, TW, TH, Font, FontSize);
	DrawText(Label, bEnabled ? FLinearColor::White : FLinearColor(0.6f, 0.6f, 0.6f),
		X + (W - TW) * 0.5f, Y + (H - TH) * 0.5f - 1.f, Font, FontSize);
	AddHitBox(FVector2D(X, Y), FVector2D(W, H), Id, true, 10);
}

// ---- Status bar: cash, day, reputation tier, fee, etc. ----
void ATTHUD::DrawStatusBar(float W, float H)
{
	ATTGameMode* GM = GetWorld()->GetAuthGameMode<ATTGameMode>();
	if (!GM) return;
	UFont* Font = GEngine->GetLargeFont();

	// Gradient bar background
	DrawRect(SRGB(20, 25, 35, 240), 0.f, 0.f, W, 72.f);
	DrawRect(SRGB(35, 42, 55, 200), 0.f, 0.f, W, 36.f);
	DrawRect(SRGB(255, 180, 50, 200), 0.f, 70.f, W, 3.f); // accent line

	// Cash display - big and prominent
	const FString CashStr = FString::Printf(TEXT("$%.0f"), GM->Cash);
	float CW = 0.f, CH = 0.f;
	GetTextSize(CashStr, CW, CH, Font, 1.6f);
	DrawText(CashStr, FLinearColor(0.4f, 1.0f, 0.5f), 20.f, 10.f, Font, 1.6f);

	// Prestige indicator
	if (GM->PrestigeLevel > 0)
	{
		const FString PStr = FString::Printf(TEXT("P%d +%d%%"), GM->PrestigeLevel, GM->PrestigeLevel * 15);
		DrawText(PStr, FLinearColor(1.0f, 0.84f, 0.0f, 0.9f), 20.f, 48.f, Font, 0.7f);
	}

	// Day and season
	const FString DayStr = FString::Printf(TEXT("Day %d"), GM->Day);
	DrawText(DayStr, FLinearColor(0.8f, 0.85f, 0.95f), 170.f, 12.f, Font, 1.0f);

	// Season
	const TCHAR* SeasonName = TTData::SeasonName(GM->CurrentSeason);
	FLinearColor SeasonColor = TTData::SeasonTint(GM->CurrentSeason);
	SeasonColor.A = 0.8f;
	DrawText(SeasonName, SeasonColor, 170.f, 40.f, Font, 0.75f);

	// Reputation with tier
	const FLinearColor TierColor = TTData::ReputationTierColor(GM->Reputation);
	const TCHAR* TierName = TTData::ReputationTier(GM->Reputation);

	// Stars
	const int32 FullStars = FMath::FloorToInt(GM->Reputation);
	const int32 EmptyStars = 5 - FullStars;
	FString StarStr;
	for (int32 i = 0; i < FullStars; i++) StarStr += TEXT("*");
	for (int32 i = 0; i < EmptyStars; i++) StarStr += TEXT(".");
	DrawText(StarStr, TierColor, 310.f, 10.f, Font, 1.3f);

	// Rating number and tier
	const FString RepStr = FString::Printf(TEXT("%.1f - %s"), GM->Reputation, TierName);
	DrawText(RepStr, TierColor, 310.f, 42.f, Font, 0.8f);

	// Fee display
	const FString FeeStr = FString::Printf(TEXT("Fee $%.2f"), GM->Fee);
	DrawText(FeeStr, SRGB(220, 200, 130), 560.f, 12.f, Font, 0.9f);

	// Queue status
	const FString QueueStr = FString::Printf(TEXT("Queue %d/%d"), GM->Queue.Num(), TTData::MaxQueue);
	const FLinearColor QueueColor = GM->Queue.Num() >= TTData::MaxQueue - 1 ? SRGB(255, 100, 100) : SRGB(180, 200, 220);
	DrawText(QueueStr, QueueColor, 560.f, 42.f, Font, 0.8f);

	// Stalls
	const FString StallStr = FString::Printf(TEXT("Stalls %d/%d"), GM->Stalls.Num(), TTData::MaxStalls);
	DrawText(StallStr, SRGB(180, 220, 180), 720.f, 12.f, Font, 0.9f);

	// Cleaners
	const FString CleanStr = FString::Printf(TEXT("Cleaners %d"), GM->Employees);
	DrawText(CleanStr, SRGB(140, 180, 255), 720.f, 42.f, Font, 0.8f);

	// Served / Lost
	const FString ServStr = FString::Printf(TEXT("Served %d | Lost %d"), GM->Served, GM->Lost);
	DrawText(ServStr, SRGB(160, 170, 180), 900.f, 12.f, Font, 0.85f);

	// Rush hour indicator
	const float DayProgress = GM->DayTime / TTData::DayLengthSeconds;
	const float RushNow = TTData::RushHourMul(DayProgress);
	if (RushNow > 1.2f)
	{
		const FString RushStr = TEXT("RUSH HOUR!");
		DrawText(RushStr, SRGB(255, 180, 50, (uint8)(200 + PulseAlpha(5.f) * 55)), 900.f, 42.f, Font, 0.85f);
	}

	// Marketing indicator
	if (GM->IsMarketingActive())
	{
		const FString MktStr = TEXT("MARKETING ACTIVE");
		DrawText(MktStr, SRGB(255, 140, 50, (uint8)(180 + PulseAlpha(4.f) * 75)), 1100.f, 12.f, Font, 0.8f);
	}

	// Combo indicator
	if (GM->GetCombo() >= 2)
	{
		const FString ComboStr = FString::Printf(TEXT("COMBO x%d!"), GM->GetCombo());
		const float Alpha = 200.f + PulseAlpha(8.f) * 55.f;
		DrawText(ComboStr, SRGB(255, 200, 50, (uint8)Alpha), 1100.f, 42.f, Font, 1.0f);
	}

	// Supplies bar
	const float SupplyBarW = 120.f;
	const float SupplyBarH = 12.f;
	const float SupplyX = W - SupplyBarW - 20.f;
	const float SupplyY = 12.f;
	DrawRect(SRGB(40, 40, 50), SupplyX, SupplyY, SupplyBarW, SupplyBarH);
	FLinearColor SupplyColor = GM->Supplies > 0.5f ? SRGB(100, 200, 120) : GM->Supplies > 0.2f ? SRGB(220, 180, 50) : SRGB(220, 60, 60);
	DrawRect(SupplyColor, SupplyX, SupplyY, SupplyBarW * GM->Supplies, SupplyBarH);
	DrawText(TEXT("Supplies"), SRGB(180, 180, 180), SupplyX, SupplyY + 14.f, Font, 0.6f);

	// Day progress bar at bottom of status area
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.3f), 0.f, 68.f, W, 5.f);
	// Color changes based on rush hour
	FLinearColor DayBarColor = SRGB(255, 220, 100);
	if (RushNow > 1.3f) DayBarColor = SRGB(255, 140, 50);
	else if (RushNow < 0.8f) DayBarColor = SRGB(100, 140, 180);
	DrawRect(DayBarColor, 0.f, 68.f, W * DayProgress, 5.f);

	// Comfort indicator
	const FString ComfortStr = FString::Printf(TEXT("Comfort %d/4"), GM->Comfort);
	DrawText(ComfortStr, SRGB(200, 160, 255), W - 200.f, 40.f, Font, 0.7f);
}

// ---- Notification popup system ----
void ATTHUD::DrawNotifications(float W, float H)
{
	ATTGameMode* GM = GetWorld()->GetAuthGameMode<ATTGameMode>();
	if (!GM) return;
	UFont* Font = GEngine->GetLargeFont();

	const TArray<FTTNotification>& Notes = GM->GetNotifications();
	float Y = 90.f;

	for (int32 i = 0; i < Notes.Num(); i++)
	{
		const FTTNotification& N = Notes[i];
		const float Progress = N.Elapsed / N.Duration;
		const float Alpha = Progress < 0.1f ? Progress / 0.1f : Progress > 0.8f ? (1.f - Progress) / 0.2f : 1.f;

		float TW = 0.f, TH = 0.f;
		GetTextSize(N.Text, TW, TH, Font, 0.85f);

		const float X = 16.f;
		const float Pad = 10.f;

		// Slide in from left
		const float SlideOffset = (1.f - FMath::Clamp(N.Elapsed / 0.3f, 0.f, 1.f)) * 50.f;

		// Background with rounded-look
		DrawRect(FLinearColor(0.05f, 0.08f, 0.12f, 0.85f * Alpha), X + SlideOffset - 4.f, Y - 4.f, TW + Pad * 2 + 8.f, TH + Pad * 2);
		DrawRect(FLinearColor(N.Color.R, N.Color.G, N.Color.B, 0.15f * Alpha), X + SlideOffset - 2.f, Y - 2.f, TW + Pad * 2 + 4.f, TH + Pad + 4);

		// Left accent bar
		DrawRect(FLinearColor(N.Color.R, N.Color.G, N.Color.B, 0.9f * Alpha), X + SlideOffset - 4.f, Y - 4.f, 3.f, TH + Pad * 2);

		DrawText(N.Text, FLinearColor(N.Color.R, N.Color.G, N.Color.B, Alpha), X + SlideOffset + Pad, Y + Pad - 2.f, Font, 0.85f);

		Y += TH + Pad * 2 + 6.f;
	}
}

// ---- Active event banner ----
void ATTHUD::DrawEventBanner(float W, float H)
{
	ATTGameMode* GM = GetWorld()->GetAuthGameMode<ATTGameMode>();
	if (!GM || !GM->GetActiveEvent()) return;
	UFont* Font = GEngine->GetLargeFont();

	const FTTEvent* Evt = GM->GetActiveEvent();
	const FString BannerStr = FString::Printf(TEXT("EVENT: %s"), Evt->Title);

	float TW = 0.f, TH = 0.f;
	GetTextSize(BannerStr, TW, TH, Font, 1.0f);

	const float BarW = TW + 40.f;
	const float BarH = TH + 16.f;
	const float X = W * 0.5f - BarW * 0.5f;
	const float Y = 76.f;

	// Pulsing background
	const float Pulse = PulseAlpha(3.f);
	DrawRect(FLinearColor(0.6f, 0.3f, 0.0f, 0.7f + Pulse * 0.15f), X, Y, BarW, BarH);
	DrawRect(FLinearColor(1.f, 0.8f, 0.2f, 0.3f + Pulse * 0.2f), X, Y, BarW, BarH * 0.45f);

	// Border
	DrawRect(FLinearColor(1.f, 0.7f, 0.1f, 0.8f), X, Y, BarW, 2.f);
	DrawRect(FLinearColor(1.f, 0.7f, 0.1f, 0.8f), X, Y + BarH - 2.f, BarW, 2.f);

	DrawText(BannerStr, FLinearColor(1.f, 0.9f, 0.5f), X + 20.f, Y + 6.f, Font, 1.0f);

	// Description below
	float DW = 0.f, DH = 0.f;
	GetTextSize(Evt->Description, DW, DH, Font, 0.7f);
	DrawText(Evt->Description, FLinearColor(1.f, 0.9f, 0.7f, 0.8f), X + (BarW - DW) * 0.5f, Y + BarH + 2.f, Font, 0.7f);
}

// ---- Daily challenge tracker ----
void ATTHUD::DrawChallengeTracker(float W, float H)
{
	ATTGameMode* GM = GetWorld()->GetAuthGameMode<ATTGameMode>();
	if (!GM || !GM->GetActiveChallenge()) return;
	UFont* Font = GEngine->GetLargeFont();

	const FTTChallenge* Ch = GM->GetActiveChallenge();
	int32 Prog = GM->GetChallengeProgress();
	const bool bDone = GM->GetChallengeComplete();

	// Live progress for the "keep all stalls clean" timer challenge.
	if (!bDone && FString(Ch->Type) == TEXT("allclean"))
	{
		Prog = FMath::Min((int32)GM->GetAllCleanSeconds(), Ch->Target);
	}

	const FString TitleStr = TEXT("DAILY CHALLENGE");
	const FString DescStr = Ch->Description;
	// Binary goals (Target 0, e.g. "lose no customers") show a friendly status
	// instead of a nonsense "0 / 0".
	FString ProgStr;
	float BarProgress;
	if (Ch->Target <= 0)
	{
		if (bDone) { ProgStr = TEXT("COMPLETE!"); BarProgress = 1.f; }
		else
		{
			ProgStr = FString::Printf(TEXT("Lost so far: %d"), GM->TodayLost);
			BarProgress = GM->TodayLost == 0 ? 1.f : 0.15f;
		}
	}
	else
	{
		ProgStr = bDone ? TEXT("COMPLETE!") : FString::Printf(TEXT("%d / %d"), FMath::Min(Prog, Ch->Target), Ch->Target);
		BarProgress = FMath::Clamp((float)Prog / (float)Ch->Target, 0.f, 1.f);
	}
	const FString RewardStr = FString::Printf(TEXT("Reward: $%.0f"), Ch->Reward);

	float TW = 0.f, TH = 0.f;
	GetTextSize(DescStr, TW, TH, Font, 0.75f);

	const float PanelW = FMath::Max(TW + 30.f, 260.f);
	const float PanelH = 80.f;
	const float X = W - PanelW - 16.f;
	const float Y = 120.f;

	// Panel background
	DrawRect(FLinearColor(0.05f, 0.1f, 0.15f, 0.85f), X, Y, PanelW, PanelH);

	// Color accent based on completion
	FLinearColor Accent = bDone ? SRGB(50, 200, 100) : SRGB(80, 180, 220);
	DrawRect(Accent, X, Y, PanelW, 2.f);
	DrawRect(Accent, X, Y, 2.f, PanelH);

	// Title
	DrawText(TitleStr, FLinearColor(0.4f, 0.9f, 1.0f), X + 10.f, Y + 4.f, Font, 0.65f);

	// Description
	DrawText(DescStr, FLinearColor::White, X + 10.f, Y + 22.f, Font, 0.75f);

	// Progress
	DrawText(ProgStr, bDone ? SRGB(100, 255, 130) : SRGB(255, 220, 100), X + 10.f, Y + 44.f, Font, 0.8f);

	// Reward
	DrawText(RewardStr, SRGB(220, 200, 100, 0.8f), X + 10.f, Y + 64.f, Font, 0.6f);

	// Progress bar
	const float BarW = PanelW - 20.f;
	const float BarY = Y + PanelH - 6.f;
	DrawRect(SRGB(30, 30, 40), X + 10.f, BarY, BarW, 4.f);
	DrawRect(Accent, X + 10.f, BarY, BarW * BarProgress, 4.f);
}

// ---- Stats panel (toggled) ----
void ATTHUD::DrawStatsPanel(float W, float H)
{
	if (!bStatsVisible) return;
	ATTGameMode* GM = GetWorld()->GetAuthGameMode<ATTGameMode>();
	if (!GM) return;
	UFont* Font = GEngine->GetLargeFont();

	const float PanelW = 320.f;
	const float PanelH = 480.f;
	const float X = W - PanelW - 20.f;
	const float Y = H - PanelH - 100.f;

	// Background
	DrawRect(FLinearColor(0.02f, 0.04f, 0.08f, 0.92f), X, Y, PanelW, PanelH);
	DrawRect(SRGB(80, 140, 200, 180), X, Y, PanelW, 2.f);

	float TY = Y + 12.f;
	DrawText(TEXT("STATISTICS"), SRGB(80, 180, 255), X + 16.f, TY, Font, 1.1f); TY += 30.f;
	DrawRect(SRGB(80, 140, 200, 60), X + 16.f, TY, PanelW - 32.f, 1.f); TY += 12.f;

	auto Stat = [&](const FString& Label, const FString& Value, FLinearColor Color)
	{
		DrawText(Label, SRGB(160, 170, 180), X + 16.f, TY, Font, 0.75f);
		float VW = 0.f, VH = 0.f;
		GetTextSize(Value, VW, VH, Font, 0.85f);
		DrawText(Value, Color, X + PanelW - 16.f - VW, TY, Font, 0.85f);
		TY += 26.f;
	};

	Stat(TEXT("Total Served"), FString::Printf(TEXT("%d"), GM->TotalServed), SRGB(100, 220, 150));
	Stat(TEXT("Total Cleaned"), FString::Printf(TEXT("%d"), GM->TotalCleaned), SRGB(150, 200, 255));
	Stat(TEXT("Total Earned"), FString::Printf(TEXT("$%.0f"), GM->TotalEarned), SRGB(220, 200, 80));
	Stat(TEXT("Best Combo"), FString::Printf(TEXT("x%d"), GM->BestCombo), SRGB(255, 180, 50));
	Stat(TEXT("VIPs Served"), FString::Printf(TEXT("%d"), GM->VIPsServed), SRGB(180, 130, 255));
	Stat(TEXT("Turned Away"), FString::Printf(TEXT("%d"), GM->TurnedAway), SRGB(230, 130, 130));
	Stat(TEXT("Prestige Level"), FString::Printf(TEXT("%d (+%d%%)"), GM->PrestigeLevel, GM->PrestigeLevel * 15), SRGB(255, 215, 0));

	TY += 8.f;
	DrawRect(SRGB(80, 140, 200, 60), X + 16.f, TY, PanelW - 32.f, 1.f); TY += 12.f;
	DrawText(TEXT("ACHIEVEMENTS"), SRGB(255, 215, 0), X + 16.f, TY, Font, 0.9f); TY += 24.f;

	// Achievement list
	const TArray<FTTAchievement>& Achs = TTData::Achievements();
	int32 Unlocked = 0;
	for (const FTTAchievement& A : Achs)
	{
		if (GM->HasAchievement(A.Id)) Unlocked++;
	}
	Stat(TEXT("Unlocked"), FString::Printf(TEXT("%d / %d"), Unlocked, Achs.Num()), SRGB(255, 215, 0));

	// Today's stats
	TY += 8.f;
	DrawRect(SRGB(80, 140, 200, 60), X + 16.f, TY, PanelW - 32.f, 1.f); TY += 12.f;
	DrawText(TEXT("TODAY"), SRGB(120, 200, 150), X + 16.f, TY, Font, 0.9f); TY += 24.f;
	Stat(TEXT("Served Today"), FString::Printf(TEXT("%d"), GM->TodayServed), SRGB(100, 220, 150));
	Stat(TEXT("Earned Today"), FString::Printf(TEXT("$%.0f"), GM->TodayEarned), SRGB(220, 200, 80));
	Stat(TEXT("Cleaned Today"), FString::Printf(TEXT("%d"), GM->TodayCleaned), SRGB(150, 200, 255));
	Stat(TEXT("Lost Today"), FString::Printf(TEXT("%d"), GM->TodayLost), GM->TodayLost > 0 ? SRGB(255, 100, 100) : SRGB(100, 200, 100));
}

// ---- Action bar at bottom ----
void ATTHUD::DrawActionBar(float W, float H)
{
	ATTGameMode* GM = GetWorld()->GetAuthGameMode<ATTGameMode>();
	if (!GM) return;

	// Action bar background
	const float BarH = 80.f;
	const float BY = H - BarH - 10.f;
	DrawRect(FLinearColor(0.02f, 0.03f, 0.06f, 0.9f), 0.f, BY - 6.f, W, BarH + 16.f);
	DrawRect(SRGB(255, 180, 50, 120), 0.f, BY - 6.f, W, 2.f); // top accent

	const float Gap = 8.f;
	const int32 NumButtons = 7; // Build, Hire, Upgrade, FeeDown, FeeUp, Market, Prestige/Stats
	const float BW = FMath::Min(180.f, (W - (NumButtons + 1) * Gap) / NumButtons);
	const float BH = 58.f;
	float X = Gap;
	const float ButtonY = BY + 4.f;

	Button(FString::Printf(TEXT("Build $%d"), (int32)TTData::StallPrice), "Build", X, ButtonY, BW, BH,
		GM->Cash >= TTData::StallPrice && GM->Stalls.Num() < TTData::MaxStalls); X += BW + Gap;

	Button(FString::Printf(TEXT("Hire $%d"), GM->HireCost()), "Hire", X, ButtonY, BW, BH,
		GM->Cash >= GM->HireCost() && GM->Employees < 4); X += BW + Gap;

	Button(GM->Comfort >= 4 ? TEXT("Max comfort") : FString::Printf(TEXT("Upgrade $%d"), GM->UpgradeCost()), "Upgrade", X, ButtonY, BW, BH,
		GM->Comfort < 4 && GM->Cash >= GM->UpgradeCost()); X += BW + Gap;

	Button(TEXT("Fee -"), "FeeDown", X, ButtonY, BW, BH, true, SRGB(160, 120, 50)); X += BW + Gap;
	Button(TEXT("Fee +"), "FeeUp", X, ButtonY, BW, BH, true, SRGB(160, 120, 50)); X += BW + Gap;

	// Marketing cost uses the game mode's real formula (it grows with the level).
	const float MarketCost = GM->MarketingCost();
	const bool bMarketMaxed = GM->GetMarketingLevel() >= TTData::MarketingMaxLevel;
	Button(bMarketMaxed ? TEXT("Ad MAX") : FString::Printf(TEXT("Ad $%d"), (int32)MarketCost), "Market", X, ButtonY, BW, BH,
		!bMarketMaxed && GM->Cash >= MarketCost && !GM->IsMarketingActive()); X += BW + Gap;

	// Prestige (two-click confirm - it wipes the run!) or Stats button
	if (GM->CanPrestige())
	{
		const bool bConfirm = bPrestigeArmed();
		Button(bConfirm ? TEXT("SURE?!") : FString::Printf(TEXT("PRESTIGE %d"), GM->PrestigeLevel + 1), "Prestige", X, ButtonY, BW, BH,
			true, bConfirm ? SRGB(220, 60, 40) : SRGB(255, 200, 0));
	}
	else
	{
		Button(TEXT("Stats [X]"), "Stats", X, ButtonY, BW, BH, true);
	}
}

// ---- Cleaning progress bar ----
void ATTHUD::DrawCleaningBar(float W, float H)
{
	ATTPlayer* P = Cast<ATTPlayer>(GetOwningPawn());
	if (!P || !P->bNearDirty || P->CleanProgress <= 0.f) return;
	UFont* Font = GEngine->GetLargeFont();

	const float BW = 280.f;
	const float BH = 20.f;
	const float X = W * 0.5f - BW * 0.5f;
	const float Y = H - 180.f;

	// Background
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f), X - 4.f, Y - 28.f, BW + 8.f, BH + 36.f);

	// Label with pulse
	const float Alpha = 0.7f + PulseAlpha(6.f) * 0.3f;
	DrawText(TEXT("SCRUBBING..."), FLinearColor(1.f, 0.85f, 0.3f, Alpha), X, Y - 24.f, Font, 0.9f);

	// Progress bar with rounded feel
	DrawRect(FLinearColor(0.1f, 0.1f, 0.15f, 0.8f), X, Y, BW, BH);
	const FLinearColor BarColor(1.f, 0.85f - P->CleanProgress * 0.2f, 0.3f);
	DrawRect(BarColor, X, Y, BW * P->CleanProgress, BH);

	// Shine on bar
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.15f), X, Y, BW * P->CleanProgress, BH * 0.4f);

	// Percentage
	const FString PctStr = FString::Printf(TEXT("%.0f%%"), P->CleanProgress * 100.f);
	float PW = 0.f, PH = 0.f;
	GetTextSize(PctStr, PW, PH, Font, 0.7f);
	DrawText(PctStr, FLinearColor::White, X + BW * 0.5f - PW * 0.5f, Y + 2.f, Font, 0.7f);
}

// ---- Stall status indicators ----
void ATTHUD::DrawStallIndicators(float W, float H)
{
	ATTGameMode* GM = GetWorld()->GetAuthGameMode<ATTGameMode>();
	if (!GM) return;
	UFont* Font = GEngine->GetLargeFont();

	const float TotalW = GM->Stalls.Num() * 50.f + (GM->Stalls.Num() - 1) * 6.f;
	float X = W * 0.5f - TotalW * 0.5f;
	const float Y = H - 230.f;

	for (ATTStall* S : GM->Stalls)
	{
		if (!S) continue;
		FLinearColor C;
		if (S->bDirty) C = SRGB(180, 80, 30);
		else if (S->bOccupied) C = SRGB(220, 160, 30);
		else if (S->bReserved) C = SRGB(80, 120, 200);
		else C = SRGB(70, 180, 100);

		// Draw stall indicator as colored rectangle
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X, Y, 44.f, 44.f);
		DrawRect(C, X + 2.f, Y + 2.f, 40.f, 40.f);
		DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.2f), X + 2.f, Y + 2.f, 40.f, 16.f);

		X += 50.f;
	}
}

// ---- Season tint overlay ----
void ATTHUD::DrawSeasonIndicator(float W, float H)
{
	ATTGameMode* GM = GetWorld()->GetAuthGameMode<ATTGameMode>();
	if (!GM) return;

	// Subtle seasonal tint overlay on the whole screen
	FLinearColor Tint = TTData::SeasonTint(GM->CurrentSeason);
	DrawRect(Tint, 0.f, 0.f, W, H);
}

// ---- Title screen ----
void ATTHUD::DrawTitleScreen(float W, float H)
{
	UFont* Font = GEngine->GetLargeFont();
	ATTGameMode* GM = GetWorld()->GetAuthGameMode<ATTGameMode>();

	DrawRect(FLinearColor(0.01f, 0.02f, 0.04f, 0.92f), 0.f, 0.f, W, H);

	// Decorative gradient overlay
	DrawRect(FLinearColor(0.05f, 0.08f, 0.15f, 0.3f), 0.f, 0.f, W, H * 0.4f);

	if (UTexture2D* Logo = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/icon_512.icon_512")))
	{
		const float LogoSize = 140.f + PulseAlpha(1.5f) * 8.f;
		DrawTexture(Logo, W * 0.5f - LogoSize * 0.5f, H * 0.1f, LogoSize, LogoSize, 0.f, 0.f, 1.f, 1.f, FLinearColor::White, BLEND_Translucent);
	}

	const FString Title = TEXT("TOILET TYCOON");
	float TW = 0.f, TH = 0.f;
	GetTextSize(Title, TW, TH, Font, 3.2f);
	DrawText(Title, FLinearColor(0.93f, 0.78f, 0.45f), (W - TW) * 0.5f, H * 0.32f, Font, 3.2f);

	const FString Sub = TEXT("RESTROOM EMPIRE");
	GetTextSize(Sub, TW, TH, Font, 1.2f);
	DrawText(Sub, FLinearColor(0.93f, 0.78f, 0.45f, 0.8f), (W - TW) * 0.5f, H * 0.32f + 100.f, Font, 1.2f);

	// Prestige level display
	if (GM && GM->PrestigeLevel > 0)
	{
		const FString PStr = FString::Printf(TEXT("Prestige Level %d - +%d%% Income"), GM->PrestigeLevel, GM->PrestigeLevel * 15);
		GetTextSize(PStr, TW, TH, Font, 0.9f);
		DrawText(PStr, FLinearColor(1.0f, 0.84f, 0.0f), (W - TW) * 0.5f, H * 0.32f + 140.f, Font, 0.9f);
	}

	Button(GM && GM->Day > 1 ? TEXT("CONTINUE") : TEXT("START GAME"), "Start", W * 0.5f - 140.f, H * 0.56f, 280.f, 68.f, true);

	// Controls info
	const FString Controls = TEXT("WASD/Click to move | Stand by a dirty stall to scrub | B Build - H Hire - U Upgrade - M Ad - X Stats");
	GetTextSize(Controls, TW, TH, Font, 0.8f);
	DrawText(Controls, FLinearColor(1.f, 1.f, 1.f, 0.5f), (W - TW) * 0.5f, H * 0.56f + 100.f, Font, 0.8f);

	// Features list
	const float ListX = W * 0.5f - 200.f;
	float ListY = H * 0.56f + 140.f;
	auto Feature = [&](const FString& Text)
	{
		DrawText(FString::Printf(TEXT("> %s"), *Text), FLinearColor(0.6f, 0.7f, 0.8f, 0.6f), ListX, ListY, Font, 0.75f);
		ListY += 24.f;
	};
	Feature(TEXT("Random events every day"));
	Feature(TEXT("Daily challenges for bonus cash"));
	Feature(TEXT("Combo system - clean fast for bonuses"));
	Feature(TEXT("Marketing campaigns"));
	Feature(TEXT("Prestige system"));
}

// ---- Main draw ----
void ATTHUD::DrawHUD()
{
	Super::DrawHUD();
	ATTGameMode* GM = GetWorld()->GetAuthGameMode<ATTGameMode>();
	if (!GM || !Canvas) return;

	AnimTime = GetWorld()->GetTimeSeconds();

	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;

	if (!GM->bStarted)
	{
		DrawTitleScreen(W, H);
		return;
	}

	// Season tint
	DrawSeasonIndicator(W, H);

	// Status bar
	DrawStatusBar(W, H);

	// Event banner
	DrawEventBanner(W, H);

	// Notifications
	DrawNotifications(W, H);

	// Daily challenge
	DrawChallengeTracker(W, H);

	// Stall indicators
	DrawStallIndicators(W, H);

	// Cleaning bar
	DrawCleaningBar(W, H);

	// Stats panel
	DrawStatsPanel(W, H);

	// Message bubble
	if (GM->MessageTime > 0.f)
	{
		UFont* Font = GEngine->GetLargeFont();
		float MW = 0.f, MH = 0.f;
		GetTextSize(GM->Message, MW, MH, Font, 0.9f);
		const float MX = 16.f;
		const float MY = H - 270.f;

		// Slide-in animation
		const float Slide = FMath::Clamp((4.f - GM->MessageTime) / 0.3f, 0.f, 1.f);
		const float Offset = (1.f - Slide) * 30.f;
		const float FadeAlpha = GM->MessageTime < 1.f ? GM->MessageTime : 1.f;

		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.65f * FadeAlpha), MX + Offset - 4.f, MY - 4.f, MW + 28.f, MH + 16.f);
		DrawRect(FLinearColor(0.2f, 0.5f, 0.8f, 0.3f * FadeAlpha), MX + Offset - 4.f, MY - 4.f, MW + 28.f, 2.f);
		DrawText(GM->Message, FLinearColor(1.f, 1.f, 1.f, FadeAlpha), MX + Offset + 8.f, MY + 4.f, Font, 0.9f);
	}

	// Action bar (drawn last, on top)
	DrawActionBar(W, H);
}

void ATTHUD::NotifyHitBoxClick(FName BoxName)
{
	ATTGameMode* GM = GetWorld()->GetAuthGameMode<ATTGameMode>();
	if (!GM) return;
	TTPlay(GetWorld(), TEXT("sfx_click"));
	if (BoxName == "Start") GM->StartGame();
	else if (BoxName == "Build") GM->BuyStall();
	else if (BoxName == "Hire") GM->HireEmployee();
	else if (BoxName == "Upgrade") GM->UpgradeComfort();
	else if (BoxName == "FeeUp") GM->AdjustFee(0.25f);
	else if (BoxName == "FeeDown") GM->AdjustFee(-0.25f);
	else if (BoxName == "Market") GM->BuyMarketing();
	else if (BoxName == "Prestige")
	{
		// First click arms, second click within 6 seconds confirms the reset.
		if (bPrestigeArmed())
		{
			PrestigeArmTime = -1000.f;
			GM->DoPrestige();
		}
		else
		{
			PrestigeArmTime = AnimTime;
			TTPlay(GetWorld(), TEXT("sfx_error"), 0.6f);
		}
	}
	else if (BoxName == "Stats") ToggleStats();
}
