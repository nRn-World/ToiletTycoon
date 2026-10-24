#include "TTCustomer.h"
#include "TTGameMode.h"
#include "TTStall.h"
#include "TTTypes.h"
#include "UObject/ConstructorHelpers.h"

ATTCustomer::ATTCustomer()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
	Visual->SetupAttachment(RootComponent);
	Visual->SetCollisionProfileName(TEXT("NoCollision"));
}

void ATTCustomer::Init(int32 InTypeIndex, ATTGameMode* InGM, const FTTLook& Look)
{
	TypeIndex = InTypeIndex;
	GM = InGM;
	TTApplyLook(this, Visual, Look, -85.f); // actor Z is 85, so the floor sits 85 below it
	Speed = (Look.Age == 3 ? 170.f : Look.Age == 0 ? 230.f : 240.f) + FMath::FRand() * 90.f;
}

void ATTCustomer::SendToStall(ATTStall* InStall)
{
	Stall = InStall;
	State = ETTCustomerState::ToStall;
	Stage = 0;
}

void ATTCustomer::GiveUp()
{
	State = ETTCustomerState::Leaving;
	Visual->SetRelativeScale3D(Visual->GetRelativeScale3D() * 0.9f); // slump a little when giving up
}

bool ATTCustomer::MoveToward(const FVector& Dest, float DeltaSeconds)
{
	FVector To = Dest - GetActorLocation();
	To.Z = 0.f;
	const float Step = Speed * DeltaSeconds;
	if (To.Size() <= Step)
	{
		SetActorLocation(FVector(Dest.X, Dest.Y, GetActorLocation().Z));
		return true;
	}
	SetActorLocation(GetActorLocation() + To.GetSafeNormal() * Step);
	bMovedThisTick = true;
	SetActorRotation(FRotator(0.f, To.Rotation().Yaw + TTData::CharacterYawOffset, 0.f));
	return false;
}

void ATTCustomer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!GM) return;
	bMovedThisTick = false;
	const FTTCustomerType& T = TTData::CustomerTypes()[TypeIndex];

	switch (State)
	{
	case ETTCustomerState::Queueing:
		if (MoveToward(Target, DeltaSeconds)) SetActorRotation(FRotator(0.f, 90.f + TTData::CharacterYawOffset, 0.f)); // wait facing the camera
		WaitTime += DeltaSeconds;
		if (WaitTime > T.Patience) GM->OnCustomerGaveUp(this);
		break;

	case ETTCustomerState::ToStall:
		if (!Stall) { State = ETTCustomerState::Leaving; break; }
		if (MoveToward(Stage == 0 ? Stall->GetDoorPoint() : Stall->GetInsidePoint(), DeltaSeconds))
		{
			if (Stage == 0) { Stage = 1; }
			else { State = ETTCustomerState::Using; UseTimer = 3.f; Stall->BeginUse(); }
		}
		break;

	case ETTCustomerState::Using:
		UseTimer -= DeltaSeconds;
		if (UseTimer <= 0.f)
		{
			const bool bMess = FMath::FRand() < T.MessChance;
			Stall->EndUse(bMess);
			GM->OnCustomerServed(this, bMess);
			Stall = nullptr;
			State = ETTCustomerState::Leaving;
		}
		break;

	case ETTCustomerState::Leaving:
		if (MoveToward(GM->GetExitPoint(), DeltaSeconds)) Destroy();
		break;
	}

	// Walking sway so people don't just glide.
	const float Sway = bMovedThisTick ? FMath::Sin(GetWorld()->GetTimeSeconds() * 11.f + TypeIndex) * 6.f : 0.f;
	Visual->SetRelativeRotation(FRotator(0.f, 0.f, Sway));
}
