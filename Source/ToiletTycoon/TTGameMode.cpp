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
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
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
	return FVector(850.f - 110.f * Index, 330.f, 85.f);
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
		PC->bShowMouseCursor = true;
		PC->bEnableClickEvents = true;
	}

	int32 StallCount = 2;
	if (UTTSave* Save = Cast<UTTSave>(UGameplayStatics::LoadGameFromSlot(TEXT("TTProgress"), 0)))
	{
		Cash = Save->Cash;
		Fee = Save->Fee;
		Reputation = Save->Reputation;
		Day = Save->Day;
		Served = Save->Served;
		Lost = Save->Lost;
		Comfort = FMath::Clamp(Save->Comfort, 0, 4);
		StallCount = FMath::Clamp(Save->StallCount, 2, TTData::MaxStalls);

		// Restore persistent stats BEFORE hiring so restored employees can't
		// spuriously re-unlock achievements (achievements are below too).
		TotalCleaned = Save->TotalCleaned;
		TotalServed = Save->TotalServed;
		TotalEarned = Save->TotalEarned;
		BestCombo = Save->BestCombo;
		VIPsServed = Save->VIPsServed;
		PrestigeLevel = Save->PrestigeLevel;
		PrestigeBonus = Save->PrestigeBonus;
		MarketingLevel = Save->MarketingLevel;

		// Restore unlocked achievements
		if (!Save->UnlockedAchievements.IsEmpty())
		{
			TArray<FString> Parts;
			Save->UnlockedAchievements.ParseIntoArray(Parts, TEXT(";"), true);
			for (const FString& P : Parts) UnlockedSet.Add(P);
		}

		// Season must match the restored day, not the default Spring.
		CurrentSeason = TTData::SeasonForDay(Day);

		Say(FString::Printf(TEXT("Welcome back! Day %d - %s"), Day, TTData::SeasonName(CurrentSeason)));

		// Restore hired cleaners (after achievements/stats so no false unlocks fire).
		const int32 SavedEmployees = FMath::Clamp(Save->Employees, 0, 4);
		for (int32 i = 0; i < SavedEmployees; i++) HireEmployee();
	}
	else
	{
		Say(TEXT("Welcome to Toilet Tycoon! Keep stalls clean and customers happy."));
	}
	for (int32 i = 0; i < StallCount; i++) BuyStall(true);
	CheckAchievements();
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
	Save->TotalCleaned = TotalCleaned;
	Save->TotalServed = TotalServed;
	Save->TotalEarned = TotalEarned;
	Save->BestCombo = BestCombo;
	Save->VIPsServed = VIPsServed;
	Save->PrestigeLevel = PrestigeLevel;
	Save->PrestigeBonus = PrestigeBonus;
	Save->MarketingLevel = MarketingLevel;

	// Serialize achievements
	FString AchStr;
	for (const FString& A : UnlockedSet)
	{
		if (!AchStr.IsEmpty()) AchStr += TEXT(";");
		AchStr += A;
	}
	Save->UnlockedAchievements = AchStr;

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
		M->SetCastShadow(false);
		TTTint(M, Color);
	};

	UMaterialInterface* FlatMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Flat.M_Flat"));
	auto BoxFlat = [&](FVector Loc, FVector Scale, FLinearColor Color)
	{
		AStaticMeshActor* A = World->SpawnActor<AStaticMeshActor>(Loc, FRotator::ZeroRotator);
		A->SetMobility(EComponentMobility::Movable);
		UStaticMeshComponent* M = A->GetStaticMeshComponent();
		M->SetStaticMesh(Cube);
		M->SetMaterial(0, FlatMat ? FlatMat : Mat);
		A->SetActorScale3D(Scale);
		M->SetCastShadow(false);
		if (UMaterialInstanceDynamic* D = M->CreateAndSetMaterialInstanceDynamic(0))
		{
			D->SetVectorParameterValue(TEXT("Color"), Color);
			D->SetVectorParameterValue(TEXT("BaseColor"), Color);
		}
	};

	const FLinearColor Teal(0.16f, 0.66f, 0.70f), Cream(0.96f, 0.92f, 0.82f), Gold(0.95f, 0.76f, 0.3f);

	// Grass, sidewalk, road
	Box(FVector(0.f, 150.f, -45.f), FVector(90.f, 90.f, 0.3f), FLinearColor(0.35f, 0.72f, 0.25f));
	Box(FVector(0.f, 1140.f, -28.f), FVector(26.f, 1.f, 0.1f), FLinearColor(0.82f, 0.82f, 0.8f));
	Box(FVector(0.f, 1560.f, -30.f), FVector(60.f, 4.4f, 0.1f), FLinearColor(0.27f, 0.29f, 0.33f));
	for (int32 d = -9; d <= 9; d++) Box(FVector(d * 180.f, 1560.f, -24.f), FVector(0.9f, 0.1f, 0.02f), FLinearColor(0.95f, 0.95f, 0.9f));

	// Slab and checkerboard tiles
	Box(FVector(0.f, 140.f, -15.f), FVector(22.8f, 18.6f, 0.3f), FLinearColor(0.93f, 0.88f, 0.74f));
	for (int32 ix = -5; ix <= 5; ix++)
		for (int32 iy = 0; iy < 9; iy++)
			Box(FVector(ix * 200.f, -660.f + iy * 200.f, 1.f), FVector(2.f, 2.f, 0.02f), ((ix + iy) & 1) ? FLinearColor(0.57f, 0.81f, 0.78f) : FLinearColor(0.97f, 0.94f, 0.85f));

	// Walls
	BoxFlat(FVector(0.f, -780.f, 150.f), FVector(22.8f, 0.3f, 3.f), Teal);
	BoxFlat(FVector(0.f, -762.f, 55.f), FVector(22.6f, 0.1f, 1.1f), Cream);
	BoxFlat(FVector(0.f, -758.f, 112.f), FVector(22.6f, 0.14f, 0.05f), Gold);
	BoxFlat(FVector(0.f, -780.f, 303.f), FVector(22.8f, 0.4f, 0.08f), Gold);
	BoxFlat(FVector(-1120.f, 140.f, 150.f), FVector(0.3f, 18.6f, 3.f), Teal * 0.82f);
	BoxFlat(FVector(-1102.f, 140.f, 55.f), FVector(0.1f, 18.4f, 1.1f), Cream);
	BoxFlat(FVector(-1098.f, 140.f, 112.f), FVector(0.14f, 18.4f, 0.05f), Gold);
	BoxFlat(FVector(-1120.f, 140.f, 303.f), FVector(0.4f, 18.6f, 0.08f), Gold);

	// Low cut-away walls
	BoxFlat(FVector(0.f, 1060.f, 30.f), FVector(22.8f, 0.3f, 0.6f), Teal);
	BoxFlat(FVector(0.f, 1060.f, 62.f), FVector(23.f, 0.4f, 0.08f), Gold);
	BoxFlat(FVector(1120.f, -40.f, 30.f), FVector(0.3f, 14.4f, 0.6f), Teal);
	BoxFlat(FVector(1120.f, -40.f, 62.f), FVector(0.4f, 14.6f, 0.08f), Gold);

	// Decor
	auto Decor = [&](const TCHAR* Name, FVector Loc, float Yaw, float Height)
	{
		UStaticMesh* M = TTMesh(Name);
		if (!M) return;
		AStaticMeshActor* A = World->SpawnActor<AStaticMeshActor>(Loc, FRotator(0.f, Yaw, 0.f));
		A->SetMobility(EComponentMobility::Movable);
		TTFit(A->GetStaticMeshComponent(), M, Height);
		A->GetStaticMeshComponent()->AddRelativeLocation(Loc);
	};
	Decor(TEXT("rugDoormat"), FVector(1040.f, 870.f, 2.f), 90.f, 6.f);
	for (int32 i = 0; i < 4; i++)
	{
		Decor(i % 2 ? TEXT("bathroomSink") : TEXT("bathroomSinkSquare"), FVector(-1060.f, -380.f + i * 200.f, 0.f), -90.f, 95.f);
		Decor(TEXT("bathroomMirror"), FVector(-1092.f, -380.f + i * 200.f, 130.f), -90.f, 100.f);
	}
	Decor(TEXT("pottedPlant"), FVector(-1040.f, 980.f, 0.f), 0.f, 150.f);
	Decor(TEXT("pottedPlant"), FVector(-1040.f, -700.f, 0.f), 0.f, 130.f);
	Decor(TEXT("pottedPlant"), FVector(1040.f, -700.f, 0.f), 0.f, 140.f);
	Decor(TEXT("plantSmall1"), FVector(-1040.f, 520.f, 0.f), 0.f, 75.f);
	Decor(TEXT("plantSmall2"), FVector(-1040.f, 680.f, 0.f), 0.f, 70.f);
	Decor(TEXT("plantSmall3"), FVector(-1040.f, 840.f, 0.f), 0.f, 80.f);
	Decor(TEXT("trashcan"), FVector(1020.f, 640.f, 0.f), 0.f, 75.f);
	Decor(TEXT("lampRoundFloor"), FVector(-1040.f, 400.f, 0.f), 0.f, 175.f);
	Decor(TEXT("lampRoundFloor"), FVector(1040.f, -300.f, 0.f), 0.f, 175.f);
	Decor(TEXT("benchCushion"), FVector(-900.f, 960.f, 0.f), 0.f, 55.f);

	// Parked cars
	static const TCHAR* Cars[] = { TEXT("sedan"), TEXT("suv"), TEXT("taxi"), TEXT("hatchback-sports"), TEXT("van") };
	for (int32 c = 0; c < 5; c++)
	{
		if (UStaticMesh* CM = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Models/Cars/%s.%s"), Cars[c], Cars[c])))
		{
			AStaticMeshActor* A = World->SpawnActor<AStaticMeshActor>(FVector::ZeroVector, FRotator(0.f, TTData::CarYaw, 0.f));
			A->SetMobility(EComponentMobility::Movable);
			TTFit(A->GetStaticMeshComponent(), CM, 130.f);
			A->GetStaticMeshComponent()->AddRelativeLocation(FVector(-900.f + c * 450.f, 1470.f, -28.f));
		}
	}

	// Post-processing
	APostProcessVolume* PPV = World->SpawnActor<APostProcessVolume>(FVector::ZeroVector, FRotator::ZeroRotator);
	PPV->bUnbound = true;
	PPV->Settings.bOverride_BloomIntensity = true;
	PPV->Settings.BloomIntensity = 0.35f;
	PPV->Settings.bOverride_VignetteIntensity = true;
	PPV->Settings.VignetteIntensity = 0.12f;
	PPV->Settings.bOverride_ColorSaturation = true;
	PPV->Settings.ColorSaturation = FVector4(1.28f, 1.28f, 1.28f, 1.f);
	PPV->Settings.bOverride_AutoExposureBias = true;
	PPV->Settings.AutoExposureBias = -0.2f;
	PPV->Settings.bOverride_DynamicGlobalIlluminationMethod = true;
	PPV->Settings.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::None;
	PPV->Settings.bOverride_ReflectionMethod = true;
	PPV->Settings.ReflectionMethod = EReflectionMethod::None;

	// Lighting
	ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector(0.f, 0.f, 800.f), FRotator(-48.f, 45.f, 0.f));
	Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
	Sun->GetLightComponent()->SetIntensity(3.2f);
	Sun->GetLightComponent()->SetLightColor(FLinearColor(1.f, 0.96f, 0.88f));

	ASkyLight* Sky = World->SpawnActor<ASkyLight>(FVector(0.f, 0.f, 1000.f), FRotator::ZeroRotator);
	Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
	Sky->GetLightComponent()->SetIntensity(1.4f);
	Sky->GetLightComponent()->RecaptureSky();

	for (int32 i = 0; i < 4; i++)
	{
		APointLight* L = World->SpawnActor<APointLight>(FVector(-700.f + i * 470.f, 100.f, 450.f), FRotator::ZeroRotator);
		L->GetLightComponent()->SetMobility(EComponentMobility::Movable);
		L->PointLightComponent->SetIntensity(2500.f);
		L->PointLightComponent->SetAttenuationRadius(1600.f);
		L->PointLightComponent->SetLightColor(FLinearColor(1.f, 0.93f, 0.82f));
	}
}

void ATTGameMode::BuyStall(bool bFree)
{
	if (Stalls.Num() >= TTData::MaxStalls) { Say(TEXT("No room for more stalls.")); TTPlay(GetWorld(), TEXT("sfx_error")); return; }
	if (!bFree && Cash < TTData::StallPrice) { Say(TEXT("Not enough cash for a new stall.")); TTPlay(GetWorld(), TEXT("sfx_error")); return; }
	ATTStall* S = GetWorld()->SpawnActor<ATTStall>(StallSlot(Stalls.Num()), FRotator::ZeroRotator);
	if (!S) return;
	Stalls.Add(S);
	if (!bFree)
	{
		Cash -= TTData::StallPrice;
		Say(TEXT("New stall built!"));
		TTPlay(GetWorld(), TEXT("sfx_confirm"));
		TTPlay(GetWorld(), TEXT("sfx_door"), 0.6f);
		AddNotification(TEXT("New stall constructed!"), FLinearColor(0.3f, 0.9f, 0.4f));
		SaveProgress();
		CheckAchievements();
	}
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
		AddNotification(TEXT("New cleaner on the team!"), FLinearColor(0.3f, 0.6f, 1.0f));
	}
	ATTEmployee* E = GetWorld()->SpawnActor<ATTEmployee>(FVector(900.f, -200.f, 85.f), FRotator::ZeroRotator);
	if (E) { E->Init(this); Employees++; EmployeeActors.Add(E); }
	CheckAchievements();
}

void ATTGameMode::UpgradeComfort()
{
	if (Comfort >= 4) { Say(TEXT("Fully upgraded!")); return; }
	if (Cash < UpgradeCost()) { Say(TEXT("Not enough cash for the upgrade.")); TTPlay(GetWorld(), TEXT("sfx_error")); return; }
	Cash -= UpgradeCost();
	Comfort++;
	Say(FString::Printf(TEXT("Comfort level %d: bigger tips and happier guests."), Comfort));
	TTPlay(GetWorld(), TEXT("sfx_confirm"));
	AddNotification(FString::Printf(TEXT("Comfort upgraded to level %d!"), Comfort), FLinearColor(0.7f, 0.4f, 1.0f));
	SaveProgress();
}

void ATTGameMode::BuyMarketing()
{
	if (MarketingLevel >= TTData::MarketingMaxLevel) { Say(TEXT("Marketing is fully upgraded.")); TTPlay(GetWorld(), TEXT("sfx_error")); return; }
	const float Cost = MarketingCost();
	if (Cash < Cost) { Say(TEXT("Not enough cash for marketing.")); TTPlay(GetWorld(), TEXT("sfx_error")); return; }
	Cash -= Cost;
	MarketingTimer = TTData::MarketingDuration * (1 + 0.3f * MarketingLevel);
	MarketingLevel++;
	Say(TEXT("Marketing campaign launched! Customers incoming!"));
	TTPlay(GetWorld(), TEXT("sfx_confirm"));
	AddNotification(TEXT("Marketing active! More customers on the way!"), FLinearColor(1.0f, 0.5f, 0.2f));
	SaveProgress();
}

void ATTGameMode::DoPrestige()
{
	if (!CanPrestige()) return;
	PrestigeLevel++;
	PrestigeBonus = PrestigeLevel * 0.15f; // +15% per prestige level
	AddNotification(FString::Printf(TEXT("PRESTIGE! Level %d - +%d%% income bonus!"), PrestigeLevel, PrestigeLevel * 15),
		FLinearColor(1.0f, 0.84f, 0.0f), 8.f);
	Say(FString::Printf(TEXT("Prestige %d! Permanent +%d%% income!"), PrestigeLevel, PrestigeLevel * 15));
	TTPlay(GetWorld(), TEXT("sfx_confirm"));
	TTPlay(GetWorld(), TEXT("sfx_coin"));

	// Reset progress but keep prestige
	const int32 KeepPrestige = PrestigeLevel;
	const float KeepBonus = PrestigeBonus;
	const TSet<FString> KeepAch = UnlockedSet;
	const int32 KeepMarketing = MarketingLevel;

	Cash = TTData::StartingCash + 50.f * PrestigeLevel; // starting bonus
	Fee = 1.5f;
	Reputation = 3.f;
	Day = 1;
	DayTime = 0.f;
	Served = 0;
	Lost = 0;
	TurnedAway = 0;
	Comfort = 0;
	Employees = 0;
	TotalCleaned = 0;
	TotalServed = 0;
	TotalEarned = 0.f;
	BestCombo = 0;
	VIPsServed = 0;
	TodayServed = 0;
	TodayCleaned = 0;
	TodayEarned = 0.f;
	TodayLost = 0;
	Supplies = 1.f;
	MarketingTimer = 0.f;
	ComboCount = 0;
	ComboTimer = 0.f;
	AllCleanTimer = 0.f;
	bAllCleanTriggered = false;
	EarnRemainder = 0.f;
	ActiveChallenge = nullptr;
	ActiveEvent.EventData = nullptr;
	ActiveEvent.TimeRemaining = 0.f;
	DayLooks.Empty();

	PrestigeLevel = KeepPrestige;
	PrestigeBonus = KeepBonus;
	UnlockedSet = KeepAch;
	MarketingLevel = KeepMarketing;

	// Remove all existing stalls AND the actual cleaner actors
	// (otherwise they'd keep cleaning as unpaid ghosts).
	for (ATTStall* S : Stalls) { if (S) S->Destroy(); }
	Stalls.Empty();
	for (ATTEmployee* E : EmployeeActors) { if (E) E->Destroy(); }
	EmployeeActors.Empty();

	for (int32 i = 0; i < 2; i++) BuyStall(true);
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

	// Apply multipliers for max price
	float PriceMul = 1.f + 0.15f * Comfort + PrestigeBonus;
	if (ActiveEvent.EventData) PriceMul *= ActiveEvent.EventData->TipMul;

	if (Fee > Types[Index].MaxPrice * PriceMul) { TurnedAway++; return; }
	if (Queue.Num() >= TTData::MaxQueue) { TurnedAway++; return; }

	ATTCustomer* C = GetWorld()->SpawnActor<ATTCustomer>(GetExitPoint(), FRotator::ZeroRotator);
	if (!C) return;
	C->Init(Index, this, PickLook());
	Queue.Add(C);
}

void ATTGameMode::RollDailyEvent()
{
	const TArray<FTTEvent>& Evts = TTData::Events();
	float TotalW = 0.f;
	for (const FTTEvent& E : Evts) TotalW += E.Weight;
	float Pick = FMath::FRand() * TotalW;
	int32 Idx = 0;
	for (; Idx < Evts.Num() - 1; Idx++)
	{
		Pick -= Evts[Idx].Weight;
		if (Pick <= 0.f) break;
	}

	const FTTEvent& E = Evts[Idx];
	ActiveEvent.EventData = &E;
	ActiveEvent.TimeRemaining = E.Duration > 0.f ? E.Duration : 25.f; // default 25s

	// Apply instant effects
	Cash += E.CashEffect;
	Reputation = FMath::Clamp(Reputation + E.ReputationEffect, 1.f, 5.f);
	// Supply shortage also drains the storage for extra pressure.
	if (FString(E.Id) == TEXT("supply")) Supplies = FMath::Max(0.f, Supplies - 0.25f);

	AddNotification(FString::Printf(TEXT("EVENT: %s"), E.Title), FLinearColor(1.0f, 0.8f, 0.2f), 6.f);
	Say(FString::Printf(TEXT("%s - %s"), E.Title, E.Description));
	TTPlay(GetWorld(), E.CashEffect >= 0.f ? TEXT("sfx_confirm") : TEXT("sfx_error"));
}

void ATTGameMode::PickDailyChallenge()
{
	const TArray<FTTChallenge>& Pool = TTData::DailyChallengePool();
	const int32 Idx = FMath::RandRange(0, Pool.Num() - 1);
	ActiveChallenge = &Pool[Idx];
	ChallengeProgress = 0;
	bChallengeComplete = false;
	EarnRemainder = 0.f;
	AddNotification(FString::Printf(TEXT("DAILY CHALLENGE: %s"), ActiveChallenge->Description), FLinearColor(0.4f, 0.9f, 1.0f), 6.f);
}

void ATTGameMode::CheckChallengeProgress(const FString& Type, float Amount)
{
	if (!ActiveChallenge || bChallengeComplete) return;
	if (ActiveChallenge->Type == Type)
	{
		if (Type == TEXT("earn"))
		{
			// Accumulate fractionally so $1.50 fees don't round down to $1
			// and silently make the "earn $80" goal take way longer.
			EarnRemainder += Amount;
			const int32 Whole = (int32)EarnRemainder;
			if (Whole >= 1)
			{
				ChallengeProgress += Whole;
				EarnRemainder -= (float)Whole;
			}
		}
		else
		{
			ChallengeProgress += (int32)Amount;
		}
		if (ChallengeProgress >= ActiveChallenge->Target)
		{
			bChallengeComplete = true;
			Cash += ActiveChallenge->Reward;
			AddNotification(FString::Printf(TEXT("CHALLENGE COMPLETE! +$%.0f"), ActiveChallenge->Reward),
				FLinearColor(1.0f, 0.9f, 0.2f), 6.f);
			TTPlay(GetWorld(), TEXT("sfx_coin"));
			Say(FString::Printf(TEXT("Daily challenge complete! Earned $%.0f bonus!"), ActiveChallenge->Reward));
		}
	}
}

void ATTGameMode::RegisterCombo()
{
	if (ComboTimer > 0.f)
	{
		ComboCount++;
	}
	else
	{
		ComboCount = 1;
	}
	ComboTimer = TTData::ComboWindow;

	if (ComboCount > BestCombo) BestCombo = ComboCount;

	// The "get a 3x combo" challenge completes on a single qualifying combo.
	if (ComboCount >= 3) CheckChallengeProgress(TEXT("combo"), (float)ComboCount);

	if (ComboCount >= 2)
	{
		const float Bonus = ComboCount * 0.5f;
		Cash += Bonus;
		AddNotification(FString::Printf(TEXT("COMBO x%d! +$%.1f bonus!"), ComboCount, Bonus),
			FLinearColor(1.0f, 0.6f + ComboCount * 0.05f, 0.2f), 3.f);
		TTPlay(GetWorld(), TEXT("sfx_coin"), 0.5f + ComboCount * 0.1f);
	}
	CheckAchievements();
}

bool ATTGameMode::HasAchievement(const FString& Id) const
{
	return UnlockedSet.Contains(Id);
}

void ATTGameMode::CheckAchievements()
{
	const TArray<FTTAchievement>& Achs = TTData::Achievements();
	for (int32 i = 0; i < Achs.Num(); i++)
	{
		if (UnlockedSet.Contains(Achs[i].Id)) continue;

		bool bEarned = false;
		const FString Id(Achs[i].Id);

		if (Id == TEXT("first_clean") && TotalCleaned >= 1) bEarned = true;
		else if (Id == TEXT("ten_clean") && TotalCleaned >= 10) bEarned = true;
		else if (Id == TEXT("fifty_clean") && TotalCleaned >= 50) bEarned = true;
		else if (Id == TEXT("hundred_served") && TotalServed >= 100) bEarned = true;
		else if (Id == TEXT("fivehundred_served") && TotalServed >= 500) bEarned = true;
		else if (Id == TEXT("thousand_cash") && TotalEarned >= 1000.f) bEarned = true;
		else if (Id == TEXT("fivethousand_cash") && TotalEarned >= 5000.f) bEarned = true;
		else if (Id == TEXT("five_stars") && Reputation >= 4.95f) bEarned = true;
		else if (Id == TEXT("full_house") && Stalls.Num() >= 6) bEarned = true;
		else if (Id == TEXT("team_leader") && Employees >= 4) bEarned = true;
		else if (Id == TEXT("combo3") && BestCombo >= 3) bEarned = true;
		else if (Id == TEXT("combo5") && BestCombo >= 5) bEarned = true;
		else if (Id == TEXT("day10") && Day >= 10) bEarned = true;
		else if (Id == TEXT("day30") && Day >= 30) bEarned = true;
		else if (Id == TEXT("vip_served") && VIPsServed >= 10) bEarned = true;

		if (bEarned) UnlockAchievement(i);
	}
}

void ATTGameMode::UnlockAchievement(int32 Index)
{
	const TArray<FTTAchievement>& Achs = TTData::Achievements();
	if (Index < 0 || Index >= Achs.Num()) return;
	const FTTAchievement& A = Achs[Index];
	if (UnlockedSet.Contains(A.Id)) return;
	UnlockedSet.Add(A.Id);
	AddNotification(FString::Printf(TEXT("ACHIEVEMENT: %s - %s"), A.Title, A.Description),
		FLinearColor(1.0f, 0.84f, 0.0f), 7.f);
	Say(FString::Printf(TEXT("Achievement unlocked: %s!"), A.Title));
	TTPlay(GetWorld(), TEXT("sfx_confirm"));
	TTPlay(GetWorld(), TEXT("sfx_coin"));
	SaveProgress();
}

void ATTGameMode::AddNotification(const FString& Text, const FLinearColor& Color, float Duration)
{
	FTTNotification N;
	N.Text = Text;
	N.Color = Color;
	N.Duration = Duration;
	N.Elapsed = 0.f;
	Notifications.Add(N);

	// Keep max 5 notifications
	while (Notifications.Num() > 5) Notifications.RemoveAt(0);
}

float ATTGameMode::GetRushMultiplier() const
{
	const float DayProgress = DayTime / TTData::DayLengthSeconds;
	return TTData::RushHourMul(DayProgress);
}

void ATTGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	MessageTime -= DeltaSeconds;

	// Update notifications
	for (int32 i = Notifications.Num() - 1; i >= 0; i--)
	{
		Notifications[i].Elapsed += DeltaSeconds;
		if (Notifications[i].Elapsed >= Notifications[i].Duration)
			Notifications.RemoveAt(i);
	}

	if (!bStarted) return;

	// Combo timer decay
	if (ComboTimer > 0.f)
	{
		ComboTimer -= DeltaSeconds;
		if (ComboTimer <= 0.f) ComboCount = 0;
	}

	// Marketing timer
	if (MarketingTimer > 0.f) MarketingTimer -= DeltaSeconds;

	// Active event timer
	if (ActiveEvent.EventData && ActiveEvent.TimeRemaining > 0.f)
	{
		ActiveEvent.TimeRemaining -= DeltaSeconds;
		if (ActiveEvent.TimeRemaining <= 0.f)
		{
			AddNotification(TEXT("Event ended."), FLinearColor(0.7f, 0.7f, 0.7f), 3.f);
			ActiveEvent.EventData = nullptr;
		}
	}

	// "Keep all stalls clean" challenge tracking
	if (Stalls.Num() > 0)
	{
		bool bAllClean = true;
		for (ATTStall* S : Stalls) { if (S && S->bDirty) { bAllClean = false; break; } }
		if (bAllClean)
		{
			AllCleanTimer += DeltaSeconds;
			// Needs some activity - otherwise it completes for free before
			// the first customer has even had a chance to make a mess.
			if (!bAllCleanTriggered && AllCleanTimer >= 30.f && TodayServed >= 5)
			{
				bAllCleanTriggered = true;
				CheckChallengeProgress(TEXT("allclean"), 30.f);
			}
		}
		else
		{
			AllCleanTimer = 0.f;
		}
	}

	// Day clock
	DayTime += DeltaSeconds;
	if (DayTime >= TTData::DayLengthSeconds)
	{
		DayTime = 0.f;
		Day++;
		DayLooks.Empty();
		CurrentSeason = TTData::SeasonForDay(Day);

		// Daily costs
		const float Upkeep = 1.5f * Stalls.Num() + 4.f * Employees + TTData::SupplyCostPerDay * Stalls.Num();
		Cash -= Upkeep;

		// Supplies are restocked every morning - already paid for via the daily upkeep.
		Supplies = 1.f;

		// Check perfect day achievement
		if (TodayLost == 0 && TodayServed > 5)
		{
			if (!UnlockedSet.Contains(TEXT("no_loss_day")))
			{
				for (int32 i = 0; i < TTData::Achievements().Num(); i++)
				{
					if (FString(TTData::Achievements()[i].Id) == TEXT("no_loss_day"))
					{
						UnlockAchievement(i);
						break;
					}
				}
			}
		}

		// "Lose no customers today" challenge (needs a real day of work)
		if (TodayLost == 0 && TodayServed >= 5) CheckChallengeProgress(TEXT("nolost"), 1.f);

		// Debt has consequences: unpaid wages make cleaners quit.
		if (Cash < 0.f)
		{
			if (Employees > 0 && EmployeeActors.Num() > 0)
			{
				ATTEmployee* Quitter = EmployeeActors.Pop();
				if (Quitter) Quitter->Destroy();
				Employees = FMath::Max(0, Employees - 1);
				Say(TEXT("You can't pay wages - a cleaner quit!"));
				AddNotification(TEXT("A cleaner quit over unpaid wages!"), FLinearColor(1.0f, 0.3f, 0.3f), 5.f);
			}
			else
			{
				Reputation = FMath::Max(1.f, Reputation - 0.2f);
				Say(TEXT("In debt! Customers are losing trust."));
				AddNotification(TEXT("In debt! Reputation is suffering."), FLinearColor(1.0f, 0.3f, 0.3f), 5.f);
			}
		}

		// Reset daily stats
		TodayServed = 0;
		TodayCleaned = 0;
		TodayEarned = 0.f;
		TodayLost = 0;
		AllCleanTimer = 0.f;
		bAllCleanTriggered = false;

		Say(FString::Printf(TEXT("Day %d begins. %s. Upkeep: $%.2f"), Day, TTData::SeasonName(CurrentSeason), Upkeep));
		AddNotification(FString::Printf(TEXT("Day %d - %s"), Day, TTData::SeasonName(CurrentSeason)), FLinearColor(0.5f, 0.8f, 1.0f), 5.f);
		SaveProgress();
		TTPlay(GetWorld(), TEXT("sfx_daychime"), 0.8f);

		// Roll new event and challenge
		RollDailyEvent();
		PickDailyChallenge();
		CheckAchievements();
	}

	// Hint system
	HintTimer -= DeltaSeconds;
	if (HintTimer <= 0.f && MessageTime <= 0.f)
	{
		for (ATTStall* S : Stalls)
		{
			if (S && S->bDirty)
			{
				if (Supplies < 0.2f)
					Say(TEXT("Supplies running low! Restocking costs extra."));
				else if (Employees > 0)
					Say(TEXT("Your cleaners are on it."));
				else
					Say(TEXT("A stall is dirty - walk up to it (WASD or click) to clean it."));
				HintTimer = 14.f;
				break;
			}
		}
	}

	// Supply decay - gentle, so a full morning restock lasts the day
	// (old value 0.005 drained a 6-stall shop dry in half a minute and never recovered).
	Supplies -= DeltaSeconds * TTData::SupplyDecayPerStall * Stalls.Num();
	Supplies = FMath::Clamp(Supplies, 0.f, 1.f);
	if (Supplies < 0.1f && MessageTime <= 0.f)
	{
		Say(TEXT("Supplies almost empty! Customer satisfaction dropping!"));
	}

	// Customer spawning with rush hour, season, event and marketing modifiers
	SpawnTimer -= DeltaSeconds;
	if (SpawnTimer <= 0.f)
	{
		SpawnCustomer();

		float SpawnMul = 1.f;
		SpawnMul *= TTData::SeasonSpawnMul(CurrentSeason);
		SpawnMul *= GetRushMultiplier();
		if (ActiveEvent.EventData) SpawnMul *= ActiveEvent.EventData->SpawnMul;
		if (MarketingTimer > 0.f) SpawnMul *= 1.5f;
		SpawnMul *= (1.f + PrestigeBonus * 0.5f); // prestige also brings more customers

		const float BaseInterval = FMath::Max(1.2f, 5.f - Reputation * 0.7f);
		// Floor the interval: stacked multipliers (viral + rush + marketing...) must not
		// flood the spawn loop once the queue is already full.
		SpawnTimer = FMath::Max(0.25f, BaseInterval / SpawnMul + FMath::FRand() * 0.5f);
	}

	// Queue management
	if (Queue.Num() > 0)
	{
		for (ATTStall* S : Stalls)
		{
			if (S && S->IsAvailable())
			{
				ATTCustomer* C = Queue[0];
				Queue.RemoveAt(0);
				S->Reserve();

				// Prestige raises income; event TipMul must NOT touch the entry fee
				// (a 0.5/2.5 tip multiplier would make the toilet free or double-priced).
				const float EarnedFee = Fee * (1.f + PrestigeBonus);
				Cash += EarnedFee;
				TotalEarned += EarnedFee;
				TodayEarned += EarnedFee;

				C->SendToStall(S);

				// Challenge: earn tracking
				CheckChallengeProgress(TEXT("earn"), EarnedFee);
				break;
			}
		}
	}
	for (int32 i = 0; i < Queue.Num(); i++) Queue[i]->Target = QueueSlot(i);
}

void ATTGameMode::OnCustomerServed(ATTCustomer* C, bool bLeftMess)
{
	const TArray<FTTCustomerType>& Types = TTData::CustomerTypes();
	const FTTCustomerType& T = Types[C->TypeIndex];
	Served++;
	TotalServed++;
	TodayServed++;
	TTPlay(GetWorld(), TEXT("sfx_flush"), 0.6f);

	// Tips with event and prestige multipliers
	float TipMul = 1.f;
	if (ActiveEvent.EventData) TipMul *= ActiveEvent.EventData->TipMul;
	TipMul *= (1.f + PrestigeBonus);
	TipMul *= T.SatisfactionBonus;
	if (Supplies < 0.3f) TipMul *= 0.5f; // low supplies reduce tips

	if (FMath::FRand() < T.TipChance)
	{
		const float Tip = Fee * FMath::FRandRange(0.5f, 1.5f) * (1.f + 0.2f * Comfort) * TipMul;
		Cash += Tip;
		TotalEarned += Tip;
		TodayEarned += Tip; // tips belong in the daily earnings too
		TTPlay(GetWorld(), TEXT("sfx_coin"), 0.7f);
		Say(FString::Printf(TEXT("%s left a $%.2f tip!"), T.Name, Tip));
	}

	// Rating calculation
	float DirtyShare = 0.f;
	for (ATTStall* S : Stalls) if (S && S->bDirty) DirtyShare += 1.f / Stalls.Num();
	float Rating = 5.f - (C->WaitTime / T.Patience) * 2.f - DirtyShare * 2.f - (bLeftMess ? 0.5f : 0.f) + 0.15f * Comfort;
	Rating *= (Supplies > 0.5f ? 1.f : 0.7f + 0.3f * Supplies / 0.5f);

	// Influencer: rating has bigger impact on reputation
	if (C->TypeIndex == 8) // Influencer index
	{
		AddReview(Rating * 1.5f);
		AddNotification(TEXT("Influencer posted a review!"), FLinearColor(0.95f, 0.4f, 0.75f), 4.f);
	}
	// Health Inspector: penalty for dirty stalls
	else if (C->TypeIndex == 7) // Inspector index
	{
		if (DirtyShare > 0.2f)
		{
			Reputation = FMath::Max(1.f, Reputation - 0.5f);
			AddNotification(TEXT("Health inspector found issues! Reputation lost!"), FLinearColor(1.0f, 0.2f, 0.2f), 5.f);
		}
		else
		{
			Reputation = FMath::Min(5.f, Reputation + 0.3f);
			AddNotification(TEXT("Health inspector impressed! Bonus stars!"), FLinearColor(0.2f, 1.0f, 0.3f), 5.f);
		}
	}
	else
	{
		AddReview(Rating);
	}

	// Track VIPs served
	if (C->TypeIndex == 6) VIPsServed++; // VIP index

	// Challenge progress
	CheckChallengeProgress(TEXT("serve"), 1.f);
	if (C->TypeIndex == 6 || C->TypeIndex == 8) CheckChallengeProgress(TEXT("special"), 1.f);
}

void ATTGameMode::OnCustomerGaveUp(ATTCustomer* C)
{
	Queue.Remove(C);
	C->GiveUp();
	Lost++;
	TodayLost++;
	TTPlay(GetWorld(), TEXT("sfx_thud"), 0.8f);
	AddReview(1.f);
	Say(TEXT("A customer gave up waiting."));
	AddNotification(TEXT("Customer lost! Queue too long."), FLinearColor(1.0f, 0.3f, 0.3f), 3.f);
}

void ATTGameMode::OnStallCleaned()
{
	const float Bonus = 0.25f * (1.f + PrestigeBonus);
	Cash += Bonus;
	TotalCleaned++;
	TodayCleaned++;
	TTPlay(GetWorld(), TEXT("sfx_confirm"), 0.5f);

	// Combo system (also drives the combo challenge)
	RegisterCombo();

	// Challenge: clean tracking
	CheckChallengeProgress(TEXT("clean"), 1.f);

	CheckAchievements();
}

void ATTGameMode::OnEmployeeCleaned()
{
	// Staff work counts toward stats and cleaning challenges, but gives
	// no cash tip or combo - that's the reward for scrubbing yourself.
	TotalCleaned++;
	TodayCleaned++;
	TTPlay(GetWorld(), TEXT("sfx_confirm"), 0.3f);
	CheckChallengeProgress(TEXT("clean"), 1.f);
	CheckAchievements();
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
