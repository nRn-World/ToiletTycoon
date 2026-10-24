#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TTGameMode.generated.h"

class ATTStall;
class ATTCustomer;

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
	void BuyStall(bool bFree = false);
	void AdjustFee(float Delta);
	void SaveProgress();
	void HireEmployee();
	void UpgradeComfort();
	void StartGame() { bStarted = true; }
	ATTStall* ClaimDirtyStall();
	int32 HireCost() const { return 120 + 60 * Employees; }
	int32 UpgradeCost() const { return 100 * (Comfort + 1) * (Comfort + 1); }

	bool bStarted = false;
	int32 Comfort = 0;   // 0..4, raises tips, tolerance and ratings
	int32 Employees = 0;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	FVector GetExitPoint() const { return FVector(1450.f, 870.f, 85.f); }

	UPROPERTY() TArray<ATTStall*> Stalls;
	UPROPERTY() TArray<ATTCustomer*> Queue;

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

private:
	void BuildRoom();
	void SpawnCustomer();
	void AddReview(float Rating);
	void Say(const FString& Text);
	FVector StallSlot(int32 Index) const;
	FVector QueueSlot(int32 Index) const;

	struct FTTLook PickLook();
	TSet<int32> DayLooks; // appearances already used today - nobody repeats until the next day
	float HintTimer = 8.f;
	float SpawnTimer = 2.f;
	int32 ReviewCount = 0;
};
