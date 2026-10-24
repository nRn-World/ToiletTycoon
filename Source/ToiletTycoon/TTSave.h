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
};
