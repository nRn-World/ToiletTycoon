#include "TTPlayer.h"
#include "TTGameMode.h"
#include "TTStall.h"
#include "TTHUD.h"
#include "TTTypes.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "UObject/ConstructorHelpers.h"

ATTPlayer::ATTPlayer()
{
	PrimaryActorTick.bCanEverTick = true;

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetCapsuleComponent());
	Body->SetCollisionProfileName(TEXT("NoCollision"));

	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
	Arm->SetupAttachment(GetCapsuleComponent());
	Arm->SetUsingAbsoluteRotation(true);
	Arm->SetUsingAbsoluteLocation(true);
	Arm->SetRelativeRotation(FRotator(-34.f, -135.f, 0.f));
	Arm->TargetArmLength = 7600.f;
	Arm->bDoCollisionTest = false;

	Cam = CreateDefaultSubobject<UCameraComponent>(TEXT("Cam"));
	Cam->SetupAttachment(Arm);
	Cam->FieldOfView = 26.f;

	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 720.f, 0.f);
}

void ATTPlayer::BeginPlay()
{
	Super::BeginPlay();
	Arm->SetWorldLocation(FVector(60.f, 330.f, 0.f));
	Body->SetRelativeRotation(FRotator(0.f, TTData::CharacterYawOffset, 0.f));
	FTTLook Look; Look.Model = 8; Look.Pal = 3; Look.Age = 2; Look.Acc = 0;
	TTApplyLook(this, Body, Look, -GetCapsuleComponent()->GetScaledCapsuleHalfHeight());

	// Comfort level boosts move speed
	ATTGameMode* GM = GetWorld()->GetAuthGameMode<ATTGameMode>();
	if (GM)
	{
		MoveSpeed = 520.f + GM->GetComfort() * 40.f;
		GetCharacterMovement()->MaxWalkSpeed = MoveSpeed;
	}
}

void ATTPlayer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	APlayerController* PC = Cast<APlayerController>(GetController());
	ATTGameMode* GM = GetWorld()->GetAuthGameMode<ATTGameMode>();
	if (!PC || !GM) return;

	// Update move speed based on comfort
	MoveSpeed = 520.f + GM->GetComfort() * 40.f;
	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed;

	FVector Dir = FVector::ZeroVector;
	const FVector Fwd = FRotator(0.f, -135.f, 0.f).Vector();
	const FVector Right = FRotator(0.f, -45.f, 0.f).Vector();
	if (PC->IsInputKeyDown(EKeys::W)) Dir += Fwd;
	if (PC->IsInputKeyDown(EKeys::S)) Dir -= Fwd;
	if (PC->IsInputKeyDown(EKeys::D)) Dir += Right;
	if (PC->IsInputKeyDown(EKeys::A)) Dir -= Right;
	if (!GM->bStarted)
	{
		if (PC->WasInputKeyJustPressed(EKeys::Enter) || PC->WasInputKeyJustPressed(EKeys::SpaceBar)) GM->StartGame();
		return;
	}

	// Tap or click the floor to walk there
	bool bMoving = !Dir.IsNearlyZero();
	if (!bMoving && PC->IsInputKeyDown(EKeys::LeftMouseButton))
	{
		float MX = 0.f, MY = 0.f;
		ATTHUD* HudRef = Cast<ATTHUD>(PC->GetHUD());
		FHitResult Hit;
		if (PC->GetMousePosition(MX, MY) && !(HudRef && HudRef->GetHitBoxAtCoordinates(FVector2D(MX, MY), true))
			&& PC->GetHitResultUnderCursor(ECC_Visibility, false, Hit))
		{
			FVector To = Hit.Location - GetActorLocation();
			To.Z = 0.f;
			if (To.Size() > 70.f) { Dir = To.GetSafeNormal(); bMoving = true; }
		}
	}
	if (!Dir.IsNearlyZero()) AddMovementInput(Dir.GetSafeNormal());
	Body->SetRelativeRotation(FRotator(0.f, TTData::CharacterYawOffset, bMoving ? FMath::Sin(GetWorld()->GetTimeSeconds() * 11.f) * 6.f : 0.f));

	// Footstep sounds
	if (bMoving)
	{
		StepTimer += DeltaSeconds;
		if (StepTimer > 0.4f)
		{
			TTPlay(GetWorld(), TEXT("sfx_step"), 0.3f);
			StepTimer = 0.f;
		}
	}
	else
	{
		StepTimer = 0.35f; // next step triggers immediately when moving again
	}

	// Nearest dirty stall within reach
	ATTStall* Best = nullptr;
	float BestDist = 650.f;
	for (ATTStall* S : GM->Stalls)
	{
		if (!S || !S->bDirty) continue;
		const float D = FVector::Dist2D(S->GetActorLocation(), GetActorLocation());
		if (D < BestDist) { BestDist = D; Best = S; }
	}
	bNearDirty = Best != nullptr;

	// Cleaning is automatic while standing next to a dirty stall
	// Comfort level reduces cleaning time
	const float CleanTime = 1.5f - GM->GetComfort() * 0.1f;
	if (Best && (PC->IsInputKeyDown(EKeys::E) || !bMoving))
	{
		if (CleanTarget != Best) { CleanTarget = Best; CleanProgress = 0.f; TTPlay(GetWorld(), TEXT("sfx_scrub"), 0.8f); }
		CleanProgress += DeltaSeconds / CleanTime;
		if (CleanProgress >= 1.f)
		{
			Best->Clean();
			GM->OnStallCleaned();
			CleanProgress = 0.f;
		}
	}
	else
	{
		CleanProgress = 0.f;
		CleanTarget = nullptr;
	}

	// Keyboard shortcuts
	if (PC->WasInputKeyJustPressed(EKeys::B)) GM->BuyStall();
	if (PC->WasInputKeyJustPressed(EKeys::Up)) GM->AdjustFee(0.25f);
	if (PC->WasInputKeyJustPressed(EKeys::Down)) GM->AdjustFee(-0.25f);
	if (PC->WasInputKeyJustPressed(EKeys::M)) GM->BuyMarketing();
	if (PC->WasInputKeyJustPressed(EKeys::H)) GM->HireEmployee();
	if (PC->WasInputKeyJustPressed(EKeys::U)) GM->UpgradeComfort();
	// X toggles the stats panel (the HUD button promises this key).
	if (PC->WasInputKeyJustPressed(EKeys::X))
	{
		if (ATTHUD* Hud = Cast<ATTHUD>(PC->GetHUD())) Hud->ToggleStats();
	}
}
