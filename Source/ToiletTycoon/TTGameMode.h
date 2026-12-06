#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TTTypes.h"
#include "TTGameMode.generated.h"

class ATTStall;
class ATTCustomer;
class ATTEmployee;

// Notification for the HUD (queued messages with category)
struct FTTNotification
{
	FString Text;
	FLinearColor Color;
	float Duration;
	float Elapsed;
};

// Active event info
struct FTTActiveEvent
{
	const FTTEvent* EventData = nullptr;
	float TimeRemaining = 0.f;
};

UCLASS()
class ATTGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	ATTGameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// Called by customers, the player and the HUD.
	void OnCustomerServed(ATTCustomer* C, bool bLeftMess);
	void OnCustomerGaveUp(ATTCustomer* C);
	void OnStallCleaned();
	void OnEmployeeCleaned();   // staff cleaning counts for stats & challenges (no combo/cash)
	void BuyStall(bool bFree = false);
	void AdjustFee(float Delta);
	void SaveProgress();
	void HireEmployee();
	void UpgradeComfort();
	// Starts the game (idempotent) and rolls the first event & daily challenge.
	void StartGame()
	{
		if (bStarted) return;
		bStarted = true;
		RollDailyEvent();
		PickDailyChallenge();
	}
	ATTStall* ClaimDirtyStall();
	int32 HireCost() const { return 120 + 60 * Employees; }
	int32 UpgradeCost() const { return 100 * (Comfort + 1) * (Comfort + 1); }

	// Marketing boost
	void BuyMarketing();
	bool IsMarketingActive() const { return MarketingTimer > 0.f; }
	int32 GetMarketingLevel() const { return MarketingLevel; }
	float MarketingCost() const { return TTData::MarketingBaseCost * (1 + MarketingLevel); }

	// New: Prestige system
	void DoPrestige();
	bool CanPrestige() const { return Day >= TTData::PrestigeMinDays; }
	int32 PrestigeBonusPercent() const { return PrestigeLevel * 15; }

	// New: Combo system
	void RegisterCombo();
	int32 GetCombo() const { return ComboCount; }

	// New: Achievements
	bool HasAchievement(const FString& Id) const;
	void CheckAchievements();
	void UnlockAchievement(int32 Index);

	// New: Daily challenge
	void PickDailyChallenge();
	void CheckChallengeProgress(const FString& Type, float Amount);

	// New: Notifications
	void AddNotification(const FString& Text, const FLinearColor& Color = FLinearColor::White, float Duration = 4.f);

	// Stats accessors
	int32 GetTotalCleaned() const { return TotalCleaned; }
	int32 GetTotalServed() const { return TotalServed; }
	float GetTotalEarned() const { return TotalEarned; }
	int32 GetBestCombo() const { return BestCombo; }
	int32 GetVIPsServed() const { return VIPsServed; }
	int32 GetPrestigeLevel() const { return PrestigeLevel; }
	int32 GetComfort() const { return Comfort; }
	float GetSupplies() const { return Supplies; }

	// Active event
	const FTTEvent* GetActiveEvent() const { return ActiveEvent.EventData; }

	// Current challenge
	const FTTChallenge* GetActiveChallenge() const { return ActiveChallenge; }
	int32 GetChallengeProgress() const { return ChallengeProgress; }
	bool GetChallengeComplete() const { return bChallengeComplete; }
	float GetAllCleanSeconds() const { return AllCleanTimer; }

	// Notifications list for HUD
	const TArray<FTTNotification>& GetNotifications() const { return Notifications; }

	bool bStarted = false;
	int32 Comfort = 0;   // 0..4, raises tips, tolerance and ratings
	int32 Employees = 0;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	FVector GetExitPoint() const { return FVector(1450.f, 870.f, 85.f); }

	UPROPERTY() TArray<ATTStall*> Stalls;
	UPROPERTY() TArray<ATTCustomer*> Queue;
	UPROPERTY() TArray<ATTEmployee*> EmployeeActors;   // tracks hired cleaners so they can be removed (prestige / unpaid wages)

	float Cash = 0.f;
	float Fee = 1.5f;
	float Reputation = 3.f; // 1..5 stars
	int32 Day = 1;
	float DayTime = 0.f;
	int32 Served = 0;
	int32 Lost = 0;
	int32 TurnedAway = 0;
	FString Message;
	float MessageTime = 0.f;

	// Persistent stats
	int32 TotalCleaned = 0;
	int32 TotalServed = 0;
	float TotalEarned = 0.f;
	int32 BestCombo = 0;
	int32 VIPsServed = 0;
	int32 PrestigeLevel = 0;
	float PrestigeBonus = 0.f;

	// Today's stats (for daily challenge)
	int32 TodayServed = 0;
	int32 TodayCleaned = 0;
	float TodayEarned = 0.f;
	int32 TodayLost = 0;

	// Season info
	ETTSeason CurrentSeason = ETTSeason::Spring;

	// Supply levels (0..1, affects customer satisfaction)
	float Supplies = 1.f;

private:
	void BuildRoom();
	void SpawnCustomer();
	void AddReview(float Rating);
	void Say(const FString& Text);
	FVector StallSlot(int32 Index) const;
	FVector QueueSlot(int32 Index) const;

	struct FTTLook PickLook();
	TSet<int32> DayLooks;
	float HintTimer = 8.f;
	float SpawnTimer = 2.f;
	int32 ReviewCount = 0;

	// Combo system
	int32 ComboCount = 0;
	float ComboTimer = 0.f;

	// Active event
	FTTActiveEvent ActiveEvent;
	void RollDailyEvent();

	// "Keep all stalls clean" challenge tracking
	float AllCleanTimer = 0.f;
	bool bAllCleanTriggered = false;

	// Marketing
	float MarketingTimer = 0.f;
	int32 MarketingLevel = 0;

	// Daily challenge
	const FTTChallenge* ActiveChallenge = nullptr;
	int32 ChallengeProgress = 0;
	bool bChallengeComplete = false;
	float EarnRemainder = 0.f; // keeps fractional fees from being truncated away in the "earn" challenge

	// Achievements already unlocked this session
	TSet<FString> UnlockedSet;

	// Notifications queue
	TArray<FTTNotification> Notifications;

	// Rush hour display
	float GetRushMultiplier() const;
};
