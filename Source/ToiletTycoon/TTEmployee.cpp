#include "TTEmployee.h"
#include "TTGameMode.h"
#include "TTStall.h"
#include "TTTypes.h"
#include "UObject/ConstructorHelpers.h"

ATTEmployee::ATTEmployee()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
	Visual->SetupAttachment(RootComponent);
	Visual->SetCollisionProfileName(TEXT("NoCollision"));
}

void ATTEmployee::Init(ATTGameMode* InGM)
{
	GM = InGM;
	FTTLook Look; Look.Model = 1; Look.Pal = 5; Look.Age = 2; Look.Acc = 1;
	TTApplyLook(this, Visual, Look, -85.f);
}

void ATTEmployee::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!GM) return;

	if (!Job)
	{
		Job = GM->ClaimDirtyStall();
		Progress = 0.f;
	}

	const FVector Home(900.f, -300.f, 85.f);
	const FVector Dest = Job ? Job->GetDoorPoint() + FVector(0.f, 0.f, 70.f) : Home;
	FVector To = Dest - GetActorLocation();
	To.Z = 0.f;
	const float Step = 360.f * DeltaSeconds;
	if (To.Size() > Step)
	{
		SetActorLocation(GetActorLocation() + To.GetSafeNormal() * Step);
		SetActorRotation(FRotator(0.f, To.Rotation().Yaw + TTData::CharacterYawOffset, 0.f));
		Visual->SetRelativeRotation(FRotator(0.f, 0.f, FMath::Sin(GetWorld()->GetTimeSeconds() * 11.f) * 6.f));
		return;
	}

	Visual->SetRelativeRotation(FRotator::ZeroRotator);
	if (Job)
	{
		Progress += DeltaSeconds / 2.f;
		if (Progress >= 1.f)
		{
			Job->Clean();
			Job->bClaimed = false;
			Job = nullptr;
		}
	}
}
