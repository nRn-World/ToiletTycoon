#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TTCustomer.generated.h"

class ATTStall;
class ATTGameMode;
class UStaticMeshComponent;

UENUM()
enum class ETTCustomerState : uint8 { Queueing, ToStall, Using, Leaving };

UCLASS()
class ATTCustomer : public AActor
{
	GENERATED_BODY()
public:
	ATTCustomer();
	void Init(int32 InTypeIndex, ATTGameMode* InGM, const struct FTTLook& Look);
	void SendToStall(ATTStall* InStall);
	void GiveUp();

	virtual void Tick(float DeltaSeconds) override;

	ETTCustomerState State = ETTCustomerState::Queueing;
	FVector Target = FVector::ZeroVector;
	float WaitTime = 0.f;
	int32 TypeIndex = 0;

protected:
	bool MoveToward(const FVector& Dest, float DeltaSeconds);

	UPROPERTY() UStaticMeshComponent* Visual;
	UPROPERTY() ATTGameMode* GM = nullptr;
	UPROPERTY() ATTStall* Stall = nullptr;
	int32 Stage = 0;
	float UseTimer = 0.f;
	float Speed = 280.f;
	bool bMovedThisTick = false;
};
