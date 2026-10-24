#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TTEmployee.generated.h"

class ATTStall;
class ATTGameMode;
class UStaticMeshComponent;

// A hired cleaner: walks to dirty stalls on its own and scrubs them.
UCLASS()
class ATTEmployee : public AActor
{
	GENERATED_BODY()
public:
	ATTEmployee();
	void Init(ATTGameMode* InGM);
	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY() UStaticMeshComponent* Visual;
	UPROPERTY() ATTGameMode* GM = nullptr;
	UPROPERTY() ATTStall* Job = nullptr;
	float Progress = 0.f;
};
