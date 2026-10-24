#include "TTGameMode.h"
#include "TTCustomer.h"
#include "TTEmployee.h"
#include "GameFramework/PlayerController.h"
#include "TTHUD.h"
#include "TTPlayer.h"
#include "TTStall.h"
#include "TTSave.h"
#include "TTTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"

ATTGameMode::ATTGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = ATTPlayer::StaticClass();
	HUDClass = ATTHUD::StaticClass();
}

FVector ATTGameMode::StallSlot(int32 Index) const
{
	return FVector(-750.f + 300.f * Index, -520.f, 15.f);
}

FVector ATTGameMode::QueueSlot(int32 Index) const
{
	return FVector(700.f - 110.f * Index, 250.f, 85.f);
}

void ATTGameMode::BeginPlay()
{
	Super::BeginPlay();
	Cash = TTData::StartingCash;
	BuildRoom();
	if (USoundBase* Music = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/music_lofi.music_lofi")))
		UGameplayStatics::SpawnSound2D(this, Music, 0.45f);
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->bShowMouseCursor = true; // buttons and tap-to-move
		PC->bEnableClickEvents = true;
	}

	int32 StallCount = 2; // the starter stalls are free
	if (UTTSave* Save = Cast<UTTSave>(UGameplayStatics::LoadGameFromSlot(TEXT("TTProgress"), 0)))
	{
		Cash = Save->Cash;
		Fee = Save->Fee;
		Reputation = Save->Reputation;
		Day = Save->Day;
		Served = Save->Served;
		Lost = Save->Lost;
		Comfort = FMath::Clamp(Save->Comfort, 0, 4);
		const int32 SavedEmployees = FMath::Clamp(Save->Employees, 0, 4);
		for (int32 i = 0; i < SavedEmployees; i++) HireEmployee();
		StallCount = FMath::Clamp(Save->StallCount, 2, TTData::MaxStalls);
		Say(FString::Printf(TEXT("Welcome back! Day %d."), Day));
	}
	else
	{
		Say(TEXT("Welcome! Keep the stalls clean and the queue short."));
	}
	for (int32 i = 0; i < StallCount; i++) BuyStall(true);
}

void ATTGameMode::SaveProgress()
{
	UTTSave* Save = Cast<UTTSave>(UGameplayStatics::CreateSaveGameObject(UTTSave::StaticClass()));
	Save->Cash = Cash;
	Save->Fee = Fee;
	Save->Reputation = Reputation;
	Save->Day = Day;
	Save->StallCount = Stalls.Num();
	Save->Served = Served;
	Save->Lost = Lost;
	Save->Comfort = Comfort;
	Save->Employees = Employees;
	UGameplayStatics::SaveGameToSlot(Save, TEXT("TTProgress"), 0);
}

void ATTGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
	SaveProgress();
	Super::EndPlay(Reason);
}

void ATTGameMode::BuildRoom()
{
	UWorld* World = GetWorld();
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	auto Box = [&](FVector Loc, FVector Scale, FLinearColor Color)
	{
		AStaticMeshActor* A = World->SpawnActor<AStaticMeshActor>(Loc, FRotator::ZeroRotator);
		A->SetMobility(EComponentMobility::Movable);
		UStaticMeshComponent* M = A->GetStaticMeshComponent();
		M->SetStaticMesh(Cube);
		M->SetMaterial(0, Mat);
		A->SetActorScale3D(Scale);
		TTTint(M, Color);
	};

	Box(FVector(0.f, 150.f, -10.f), FVector(22.f, 16.f, 0.2f), FLinearColor(0.16f, 0.2f, 0.26f)); // floor
	Box(FVector(0.f, -760.f, 140.f), FVector(22.f, 0.3f, 3.f), FLinearColor(0.18f, 0.3f, 0.45f));  // back wall
	Box(FVector(-1100.f, 150.f, 140.f), FVector(0.3f, 16.f, 3.f), FLinearColor(0.2f, 0.3f, 0.4f)); // left wall
	Box(FVector(1100.f, 150.f, 140.f), FVector(0.3f, 16.f, 3.f), FLinearColor(0.2f, 0.3f, 0.4f));  // right wall
	Box(FVector(0.f, 950.f, 140.f), FVector(22.f, 0.3f, 3.f), FLinearColor(0.15f, 0.25f, 0.35f)); // front wall

	// Neon strip along the back wall.
	Box(FVector(0.f, -735.f, 260.f), FVector(20.f, 0.1f, 0.1f), FLinearColor(0.1f, 1.f, 0.9f) * 8.f);

	// Decor from the imported Kenney kit (CC0): plants, doors, sinks, mirrors, lamps, bins and mats.
	auto Decor = [&](const TCHAR* Name, FVector Loc, float Yaw, float Height)
	{
		UStaticMesh* M = TTMesh(Name);
		if (!M) return;
		AStaticMeshActor* A = World->SpawnActor<AStaticMeshActor>(Loc, FRotator(0.f, Yaw, 0.f));
		A->SetMobility(EComponentMobility::Movable);
		TTFit(A->GetStaticMeshComponent(), M, Height);
		A->GetStaticMeshComponent()->AddRelativeLocation(Loc); // the mesh is the actor root, so TTFit's offset must be added to the spawn position
	};
	Decor(TEXT("doorway"), FVector(930.f, 940.f, 0.f), 0.f, 260.f);          // entrance door
	Decor(TEXT("rugDoormat"), FVector(930.f, 820.f, 1.f), 0.f, 6.f);
	for (int32 i = 0; i < 4; i++)
	{
		Decor(i % 2 ? TEXT("bathroomSink") : TEXT("bathroomSinkSquare"), FVector(1060.f, -300.f + i * 190.f, 0.f), 90.f, 95.f);
		Decor(TEXT("bathroomMirror"), FVector(1085.f, -300.f + i * 190.f, 130.f), 90.f, 100.f);
	}
	Decor(TEXT("pottedPlant"), FVector(-1030.f, 860.f, 0.f), 0.f, 140.f);
	Decor(TEXT("pottedPlant"), FVector(-1030.f, -690.f, 0.f), 0.f, 120.f);
	Decor(TEXT("pottedPlant"), FVector(1030.f, -690.f, 0.f), 0.f, 130.f);
	Decor(TEXT("plantSmall1"), FVector(-1030.f, 300.f, 0.f), 0.f, 70.f);   // flowers along the wall
	Decor(TEXT("plantSmall2"), FVector(-1030.f, 500.f, 0.f), 0.f, 65.f);
	Decor(TEXT("plantSmall3"), FVector(-1030.f, 100.f, 0.f), 0.f, 75.f);
	Decor(TEXT("trashcan"), FVector(850.f, 880.f, 0.f), 0.f, 70.f);
	Decor(TEXT("lampRoundFloor"), FVector(-1030.f, 700.f, 0.f), 0.f, 170.f);
	Decor(TEXT("lampRoundFloor"), FVector(1030.f, 880.f, 0.f), 0.f, 170.f);
	Decor(TEXT("benchCushion"), FVector(-850.f, 120.f, 0.f), 90.f, 50.f);

	// Floor tiles from the kit on top of the base slab.
	if (UStaticMesh* TileMesh = TTMesh(TEXT("floorFull")))
	{
		const FBox TB = TileMesh->GetBoundingBox();
		const float TS = 200.f / FMath::Max(1.f, TB.GetSize().X);
		for (int32 ix = -5; ix <= 5; ix++)
		{
			for (int32 iy = 0; iy < 8; iy++)
			{
				AStaticMeshActor* T = World->SpawnActor<AStaticMeshActor>(FVector(ix * 200.f, -550.f + iy * 200.f, 0.f), FRotator::ZeroRotator);
				T->SetMobility(EComponentMobility::Movable);
				UStaticMeshComponent* TM = T->GetStaticMeshComponent();
				TM->SetStaticMesh(TileMesh);
				TM->SetCollisionProfileName(TEXT("NoCollision"));
				T->SetActorScale3D(FVector(TS, TS, TS));
				T->SetActorLocation(FVector(ix * 200.f, -550.f + iy * 200.f, 1.f - TB.Max.Z * TS) - FVector(TB.GetCenter().X * TS, TB.GetCenter().Y * TS, 0.f));
			}
		}
	}

	// Cinematic grade: bloom for the neon strip, soft vignette, richer colour.
	APostProcessVolume* PPV = World->SpawnActor<APostProcessVolume>(FVector::ZeroVector, FRotator::ZeroRotator);
	PPV->bUnbound = true;
	PPV->Settings.bOverride_BloomIntensity = true;
	PPV->Settings.BloomIntensity = 1.6f;
	PPV->Settings.bOverride_VignetteIntensity = true;
	PPV->Settings.VignetteIntensity = 0.45f;
	PPV->Settings.bOverride_ColorSaturation = true;
	PPV->Settings.ColorSaturation = FVector4(1.18f, 1.18f, 1.18f, 1.f);
	PPV->Settings.bOverride_AutoExposureBias = true;
	PPV->Settings.AutoExposureBias = 0.2f;

	ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector(0.f, 0.f, 800.f), FRotator(-55.f, 30.f, 0.f));
	Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
	Sun->GetLightComponent()->SetIntensity(1.6f);

	for (int32 i = 0; i < 4; i++)
	{
		APointLight* L = World->SpawnActor<APointLight>(FVector(-700.f + i * 470.f, 100.f, 450.f), FRotator::ZeroRotator);
		L->GetLightComponent()->SetMobility(EComponentMobility::Movable);
		L->PointLightComponent->SetIntensity(9000.f);
		L->PointLightComponent->SetAttenuationRadius(1400.f);
		L->PointLightComponent->SetLightColor(i % 2 ? FLinearColor(0.7f, 0.9f, 1.f) : FLinearColor(1.f, 0.85f, 0.9f));
	}
}

void ATTGameMode::BuyStall(bool bFree)
{
	if (Stalls.Num() >= TTData::MaxStalls) { Say(TEXT("No room for more stalls.")); TTPlay(GetWorld(), TEXT("sfx_error")); return; }
	if (!bFree && Cash < TTData::StallPrice) { Say(TEXT("Not enough cash for a new stall.")); TTPlay(GetWorld(), TEXT("sfx_error")); return; }
	ATTStall* S = GetWorld()->SpawnActor<ATTStall>(StallSlot(Stalls.Num()), FRotator::ZeroRotator);
	if (!S) return;
	Stalls.Add(S);
	if (!bFree) { Cash -= TTData::StallPrice; Say(TEXT("New stall built!")); TTPlay(GetWorld(), TEXT("sfx_confirm")); TTPlay(GetWorld(), TEXT("sfx_door"), 0.6f); SaveProgress(); }
}

void ATTGameMode::HireEmployee()
{
	if (Employees >= 4) { Say(TEXT("The team is full.")); return; }
	const bool bRestoring = !bStarted && GetWorld()->GetTimeSeconds() < 1.f;
	if (!bRestoring)
	{
		if (Cash < HireCost()) { Say(TEXT("Not enough cash to hire a cleaner.")); TTPlay(GetWorld(), TEXT("sfx_error")); return; }
		Cash -= HireCost();
		Say(TEXT("Cleaner hired! Wage is $4 per day."));
		TTPlay(GetWorld(), TEXT("sfx_confirm"));
	}
	ATTEmployee* E = GetWorld()->SpawnActor<ATTEmployee>(FVector(900.f, -200.f, 85.f), FRotator::ZeroRotator);
	if (E) { E->Init(this); Employees++; }
}

void ATTGameMode::UpgradeComfort()
{
	if (Comfort >= 4) { Say(TEXT("Fully upgraded!")); return; }
	if (Cash < UpgradeCost()) { Say(TEXT("Not enough cash for the upgrade.")); TTPlay(GetWorld(), TEXT("sfx_error")); return; }
	Cash -= UpgradeCost();
	Comfort++;
	Say(FString::Printf(TEXT("Comfort level %d: bigger tips and happier guests."), Comfort));
	TTPlay(GetWorld(), TEXT("sfx_confirm"));
	SaveProgress();
}

ATTStall* ATTGameMode::ClaimDirtyStall()
{
	for (ATTStall* S : Stalls)
	{
		if (S && S->bDirty && !S->bClaimed) { S->bClaimed = true; return S; }
	}
	return nullptr;
}

void ATTGameMode::AdjustFee(float Delta)
{
	Fee = FMath::Clamp(Fee + Delta, 0.25f, 20.f);
}

FTTLook ATTGameMode::PickLook()
{
	FTTLook L;
	for (int32 Try = 0; Try < 200; Try++)
	{
		L.Model = FMath::RandRange(0, 11);
		L.Pal = FMath::RandRange(0, 23);
		const float A = FMath::FRand();
		L.Age = A < 0.15f ? 0 : A < 0.35f ? 1 : A < 0.85f ? 2 : 3;
		const float C = FMath::FRand();
		L.Acc = (L.Age == 3 && C < 0.6f) ? 3 : (C < 0.25f && L.Age != 0) ? 1 : (C < 0.40f && L.Age != 0) ? 2 : 0;
		if (!DayLooks.Contains(L.Key())) break;
	}
	DayLooks.Add(L.Key());
	return L;
}

void ATTGameMode::SpawnCustomer()
{
	const TArray<FTTCustomerType>& Types = TTData::CustomerTypes();
	float Total = 0.f;
	for (const FTTCustomerType& T : Types) Total += T.Weight;
	float Pick = FMath::FRand() * Total;
	int32 Index = 0;
	for (; Index < Types.Num() - 1; Index++)
	{
		Pick -= Types[Index].Weight;
		if (Pick <= 0.f) break;
	}

	if (Fee > Types[Index].MaxPrice * (1.f + 0.15f * Comfort)) { TurnedAway++; return; }       // price too high
	if (Queue.Num() >= TTData::MaxQueue) { TurnedAway++; return; }  // queue is full

	ATTCustomer* C = GetWorld()->SpawnActor<ATTCustomer>(FVector(950.f, 850.f, 85.f), FRotator::ZeroRotator);
	if (!C) return;
	C->Init(Index, this, PickLook());
	Queue.Add(C);
}

void ATTGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	MessageTime -= DeltaSeconds;
	if (!bStarted) return; // title screen

	// Day clock, with a daily maintenance bill per stall and wages per cleaner.
	DayTime += DeltaSeconds;
	if (DayTime >= TTData::DayLengthSeconds)
	{
		DayTime = 0.f;
		Day++;
		DayLooks.Empty();
		const float Upkeep = 1.5f * Stalls.Num() + 4.f * Employees;
		Cash -= Upkeep;
		Say(FString::Printf(TEXT("Day %d begins. Upkeep paid: $%.2f"), Day, Upkeep));
		SaveProgress();
		TTPlay(GetWorld(), TEXT("sfx_daychime"), 0.8f);
	}

	// New players need to learn that dirty (brown) stalls must be cleaned.
	HintTimer -= DeltaSeconds;
	if (HintTimer <= 0.f && MessageTime <= 0.f)
	{
		for (ATTStall* S : Stalls)
		{
			if (S && S->bDirty) { Say(Employees > 0 ? TEXT("Your cleaners are on it.") : TEXT("A stall is dirty - walk up to it (WASD or click the floor) to clean it.")); HintTimer = 14.f; break; }
		}
	}

	// Better reputation brings more customers.
	SpawnTimer -= DeltaSeconds;
	if (SpawnTimer <= 0.f)
	{
		SpawnCustomer();
		SpawnTimer = FMath::Max(1.2f, 5.f - Reputation * 0.7f + FMath::FRand());
	}

	// Front of the queue takes the first free, clean stall.
	if (Queue.Num() > 0)
	{
		for (ATTStall* S : Stalls)
		{
			if (S && S->IsAvailable())
			{
				ATTCustomer* C = Queue[0];
				Queue.RemoveAt(0);
				S->Reserve();
				Cash += Fee;
				C->SendToStall(S);
				break;
			}
		}
	}
	for (int32 i = 0; i < Queue.Num(); i++) Queue[i]->Target = QueueSlot(i);
}

void ATTGameMode::OnCustomerServed(ATTCustomer* C, bool bLeftMess)
{
	const FTTCustomerType& T = TTData::CustomerTypes()[C->TypeIndex];
	Served++;
	TTPlay(GetWorld(), TEXT("sfx_flush"), 0.6f);

	if (FMath::FRand() < T.TipChance)
	{
		const float Tip = Fee * FMath::FRandRange(0.5f, 1.5f) * (1.f + 0.2f * Comfort);
		Cash += Tip;
		TTPlay(GetWorld(), TEXT("sfx_coin"), 0.7f);
		Say(FString::Printf(TEXT("%s left a $%.2f tip."), T.Name, Tip));
	}

	float DirtyShare = 0.f;
	for (ATTStall* S : Stalls) if (S && S->bDirty) DirtyShare += 1.f / Stalls.Num();
	const float Rating = 5.f - (C->WaitTime / T.Patience) * 2.f - DirtyShare * 2.f - (bLeftMess ? 0.5f : 0.f) + 0.15f * Comfort;
	AddReview(Rating);
}

void ATTGameMode::OnCustomerGaveUp(ATTCustomer* C)
{
	Queue.Remove(C);
	C->GiveUp();
	Lost++;
	TTPlay(GetWorld(), TEXT("sfx_thud"), 0.8f);
	AddReview(1.f);
	Say(TEXT("A customer gave up waiting."));
}

void ATTGameMode::OnStallCleaned()
{
	Cash += 0.25f; // small bonus for the cleaner
	TTPlay(GetWorld(), TEXT("sfx_confirm"), 0.5f);
}

void ATTGameMode::AddReview(float Rating)
{
	Rating = FMath::Clamp(Rating, 1.f, 5.f);
	ReviewCount = FMath::Min(ReviewCount + 1, 20);
	Reputation += (Rating - Reputation) / ReviewCount;
}

void ATTGameMode::Say(const FString& Text)
{
	Message = Text;
	MessageTime = 4.f;
}
