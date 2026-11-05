#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "TTSave.generated.h"

UCLASS()
class UTTSave : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() float Cash = 0.f;
	UPROPERTY() float Fee = 1.5f;
	UPROPERTY() float Reputation = 3.f;
	UPROPERTY() int32 Day = 1;
	UPROPERTY() int32 StallCount = 2;
	UPROPERTY() int32 Served = 0;
	UPROPERTY() int32 Lost = 0;
	UPROPERTY() int32 Comfort = 0;
	UPROPERTY() int32 Employees = 0;

	// New persistent stats
	UPROPERTY() int32 TotalCleaned = 0;
	UPROPERTY() int32 TotalServed = 0;
	UPROPERTY() float TotalEarned = 0.f;
	UPROPERTY() int32 BestCombo = 0;
	UPROPERTY() int32 VIPsServed = 0;
	UPROPERTY() int32 PrestigeLevel = 0;
	UPROPERTY() float PrestigeBonus = 0.f;     // permanent income multiplier from prestige resets

	// Unlocked achievements (stored as semicolon-separated IDs)
	UPROPERTY() FString UnlockedAchievements;

	// Marketing level purchased
	UPROPERTY() int32 MarketingLevel = 0;
};
