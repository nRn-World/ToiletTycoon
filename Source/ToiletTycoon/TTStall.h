#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TTStall.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class ATTStall : public AActor
{
	GENERATED_BODY()
public:
	ATTStall();

	bool IsAvailable() const { return !bOccupied && !bReserved && !bDirty; }
	void Reserve() { bReserved = true; Refresh(); }
	void BeginUse() { bReserved = false; bOccupied = true; Refresh(); }
	void EndUse(bool bLeftMess);
	void Clean();

	FVector GetDoorPoint() const { return GetActorLocation() + FVector(0.f, 170.f, 0.f); }
	FVector GetInsidePoint() const { return GetActorLocation() + FVector(0.f, 20.f, 0.f); }

	bool bOccupied = false;
	bool bReserved = false;
	bool bDirty = false;
	bool bClaimed = false; // an employee is already on the way to clean it
	float Cleanliness = 1.f;

protected:
	virtual void BeginPlay() override;
	void Refresh();

	UPROPERTY() UStaticMeshComponent* Body;
	UPROPERTY() UStaticMeshComponent* Bowl;
	UPROPERTY() UStaticMeshComponent* WallL;
	UPROPERTY() UStaticMeshComponent* WallR;
	UPROPERTY() UStaticMeshComponent* WallBack;
	UPROPERTY() UMaterialInstanceDynamic* BodyMat;
};
