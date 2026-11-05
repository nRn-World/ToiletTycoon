#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TTPlayer.generated.h"

class ATTStall;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;

UCLASS()
class ATTPlayer : public ACharacter
{
	GENERATED_BODY()
public:
	ATTPlayer();
	virtual void Tick(float DeltaSeconds) override;

	float CleanProgress = 0.f; // 0..1, shown by the HUD
	bool bNearDirty = false;
	float MoveSpeed = 520.f;  // can be boosted by upgrades

protected:
	virtual void BeginPlay() override;

	UPROPERTY() UStaticMeshComponent* Body;
	UPROPERTY() USpringArmComponent* Arm;
	UPROPERTY() UCameraComponent* Cam;
	UPROPERTY() ATTStall* CleanTarget = nullptr;
	float StepTimer = 0.f;
};
