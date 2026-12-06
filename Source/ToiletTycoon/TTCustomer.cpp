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
	TTApplyLook(this, Visual, Look, -85.f);
	BaseRelLocation = Visual->GetRelativeLocation(); // remember the fitted spot so bobbing can't drift
	Speed = (Look.Age == 3 ? 170.f : Look.Age == 0 ? 230.f : 240.f) + FMath::FRand() * 90.f;

	// Flag special customers
	bIsVIP = (InTypeIndex == 6);       // VIP
	bIsInspector = (InTypeIndex == 7);  // Health Inspector
	bIsInfluencer = (InTypeIndex == 8); // Influencer

	// VIPs and Influencers are slightly slower (they look around)
	if (bIsVIP) Speed *= 0.85f;
	if (bIsInfluencer) Speed *= 0.9f;

	// Random bob phase offset so people don't sway in sync
	BobPhase = FMath::FRand() * 6.28f;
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
	Satisfaction = 0.2f; // unhappy
	Visual->SetRelativeScale3D(Visual->GetRelativeScale3D() * 0.9f);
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
	const TArray<FTTCustomerType>& Types = TTData::CustomerTypes();
	const FTTCustomerType& T = Types[TypeIndex];

	switch (State)
	{
	case ETTCustomerState::Queueing:
		if (MoveToward(Target, DeltaSeconds)) SetActorRotation(FRotator(0.f, 45.f + TTData::CharacterYawOffset, 0.f));
		WaitTime += DeltaSeconds;
		// Satisfaction drops while waiting
		Satisfaction = FMath::Max(0.f, 1.f - WaitTime / T.Patience);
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
			// Apply event mess multiplier
			float MessMul = 1.f;
			if (GM->GetActiveEvent()) MessMul = GM->GetActiveEvent()->MessMul;

			const bool bMess = FMath::FRand() < T.MessChance * MessMul;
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

	// Walking sway so people don't just glide
	const float Sway = bMovedThisTick ? FMath::Sin(GetWorld()->GetTimeSeconds() * 11.f + BobPhase) * 6.f : 0.f;
	// Add a subtle vertical bob for more life (absolute, relative to the fitted
	// base - the old AddRelativeLocation accumulated and made customers float away).
	const float Bob = bMovedThisTick ? FMath::Abs(FMath::Sin(GetWorld()->GetTimeSeconds() * 14.f + BobPhase)) * 3.f : 0.f;
	Visual->SetRelativeRotation(FRotator(0.f, 0.f, Sway));
	Visual->SetRelativeLocation(BaseRelLocation + FVector(0.f, 0.f, Bob));
}
