#include "TTEmployee.h"
#include "TTGameMode.h"
#include "TTStall.h"
#include "TTTypes.h"
#include "UObject/ConstructorHelpers.h"

static const TCHAR* CleanerNames[] = {
	TEXT("Bob"), TEXT("Luna"), TEXT("Max"), TEXT("Cleo"),
	TEXT("Rex"), TEXT("Ivy"), TEXT("Finn"), TEXT("Nora")
};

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
	EmployeeIndex = InGM->Employees - 1;

	// Each cleaner gets a unique look
	FTTLook Look;
	Look.Model = (EmployeeIndex * 3 + 1) % 12;
	Look.Pal = (EmployeeIndex * 7 + 5) % 24;
	Look.Age = 2;
	Look.Acc = 1; // all cleaners wear caps
	EmployeeName = CleanerNames[EmployeeIndex % 8];

	TTApplyLook(this, Visual, Look, -85.f);
	BaseRelLocation = Visual->GetRelativeLocation(); // keep the fitted spot; animations must be relative to it
	BobPhase = FMath::FRand() * 6.28f;
}

void ATTEmployee::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!GM) return;

	if (!Job)
	{
		Job = GM->ClaimDirtyStall();
		Progress = 0.f;
		bIdle = (Job == nullptr);
	}

	const FVector Home(900.f, -300.f + EmployeeIndex * 80.f, 85.f);
	const FVector Dest = Job ? Job->GetDoorPoint() + FVector(0.f, 0.f, 70.f) : Home;
	FVector To = Dest - GetActorLocation();
	To.Z = 0.f;
	const float Step = (360.f + GM->GetComfort() * 30.f) * DeltaSeconds; // comfort makes cleaners faster
	bool bMoving = false;
	if (To.Size() > Step)
	{
		SetActorLocation(GetActorLocation() + To.GetSafeNormal() * Step);
		SetActorRotation(FRotator(0.f, To.Rotation().Yaw + TTData::CharacterYawOffset, 0.f));
		bMoving = true;
		bIdle = false;
	}
	else
	{
		bIdle = true;
	}

	// Walking animation (absolute relative-location so the fitted placement survives)
	if (bMoving)
	{
		const float Sway = FMath::Sin(GetWorld()->GetTimeSeconds() * 11.f + BobPhase) * 6.f;
		const float Bob = FMath::Abs(FMath::Sin(GetWorld()->GetTimeSeconds() * 14.f + BobPhase)) * 2.f;
		Visual->SetRelativeRotation(FRotator(0.f, 0.f, Sway));
		Visual->SetRelativeLocation(BaseRelLocation + FVector(0.f, 0.f, Bob));
	}
	else
	{
		// Idle animation: slight rocking
		IdleTimer += DeltaSeconds;
		Visual->SetRelativeRotation(FRotator(0.f, 0.f, FMath::Sin(IdleTimer * 2.f) * 2.f));
		Visual->SetRelativeLocation(BaseRelLocation);
	}

	// Cleaning
	if (Job && !bMoving)
	{
		// The player may have scrubbed this stall first - release the stale job
		// instead of wastefully re-cleaning a spotless stall.
		if (!Job->bDirty)
		{
			Job->bClaimed = false;
			Job = nullptr;
			Progress = 0.f;
		}
		else
		{
			Progress += DeltaSeconds / (2.f - GM->GetComfort() * 0.15f); // comfort speeds up cleaning
			if (Progress >= 1.f)
			{
				Job->Clean();
				Job->bClaimed = false;
				Job = nullptr;
				Progress = 0.f;
				GM->OnEmployeeCleaned();
			}
		}
	}
}
