#pragma once
#include "CoreMinimal.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Components/AudioComponent.h"

// ---- Customer archetypes with expanded variety ----
struct FTTCustomerType
{
	const TCHAR* Name;
	FLinearColor Color;
	float MaxPrice;
	float Patience;     // seconds the customer waits in the queue
	float MessChance;   // chance the stall is left dirty
	float TipChance;
	float Weight;       // spawn weight
	float SatisfactionBonus; // extra satisfaction multiplier
	const TCHAR* Emoji; // fun display emoji
};

// ---- Random events that can happen each day ----
struct FTTEvent
{
	const TCHAR* Id;
	const TCHAR* Title;
	const TCHAR* Description;
	float Duration;     // seconds the event lasts (0 = instant)
	float CashEffect;   // immediate cash bonus/penalty
	float SpawnMul;     // multiplier for customer spawn rate during event
	float TipMul;       // multiplier for tips during event
	float MessMul;      // multiplier for mess chance during event
	float ReputationEffect; // immediate reputation change
	float Weight;       // chance this event is picked
};

// ---- Achievements the player can unlock ----
struct FTTAchievement
{
	const TCHAR* Id;
	const TCHAR* Title;
	const TCHAR* Description;
	const TCHAR* Icon;
	int32 Requirement;  // numeric threshold
};

// ---- Daily challenges / missions ----
struct FTTChallenge
{
	const TCHAR* Description;
	int32 Target;       // target count (0 = binary goal, e.g. "lose no customers")
	float Reward;       // cash reward
	const TCHAR* Type;  // "serve", "clean", "earn", "nolost", "combo", "special", "allclean"
};

// ---- Season / weather affects customer flow ----
enum class ETTSeason : uint8 { Spring, Summer, Autumn, Winter };

namespace TTData
{
	inline const TArray<FTTCustomerType>& CustomerTypes()
	{
		static const TArray<FTTCustomerType> Types = {
			{ TEXT("Student"),       FLinearColor(0.23f, 0.51f, 0.96f), 2.0f,  18.f, 0.15f, 0.05f, 30.f, 1.0f, TEXT("student") },
			{ TEXT("Office Worker"), FLinearColor(0.28f, 0.33f, 0.41f), 3.5f,  12.f, 0.08f, 0.20f, 25.f, 1.1f, TEXT("worker") },
			{ TEXT("Tourist"),       FLinearColor(0.06f, 0.73f, 0.51f), 4.5f,  25.f, 0.12f, 0.35f, 20.f, 1.2f, TEXT("tourist") },
			{ TEXT("Clean Freak"),   FLinearColor(0.02f, 0.71f, 0.83f), 5.0f,  15.f, 0.01f, 0.50f, 12.f, 1.0f, TEXT("cleanfreak") },
			{ TEXT("Partygoer"),     FLinearColor(0.96f, 0.62f, 0.04f), 6.0f,  30.f, 0.60f, 0.25f, 10.f, 0.8f, TEXT("party") },
			{ TEXT("Impatient"),     FLinearColor(0.94f, 0.27f, 0.27f), 3.0f,   6.f, 0.10f, 0.10f, 10.f, 0.9f, TEXT("impatient") },
			{ TEXT("VIP"),           FLinearColor(0.55f, 0.36f, 0.96f), 15.0f, 15.f, 0.05f, 0.90f,  4.f, 1.5f, TEXT("vip") },
			{ TEXT("Health Inspector"), FLinearColor(0.85f, 0.15f, 0.15f), 8.0f, 8.f,  0.00f, 0.00f,  3.f, 0.5f, TEXT("inspector") },
			{ TEXT("Influencer"),    FLinearColor(0.95f, 0.40f, 0.75f), 7.0f,  20.f, 0.05f, 0.60f,  6.f, 1.3f, TEXT("influencer") },
			{ TEXT("Elderly"),       FLinearColor(0.60f, 0.55f, 0.40f), 2.5f,  35.f, 0.10f, 0.15f,  8.f, 1.1f, TEXT("elderly") },
			{ TEXT("Food Critic"),   FLinearColor(0.70f, 0.20f, 0.50f), 10.0f, 10.f, 0.02f, 0.70f,  3.f, 1.4f, TEXT("critic") },
			{ TEXT("Regular"),       FLinearColor(0.45f, 0.65f, 0.35f), 3.0f,  22.f, 0.08f, 0.30f, 15.f, 1.2f, TEXT("regular") },
		};
		return Types;
	}

	inline const TArray<FTTEvent>& Events()
	{
		static const TArray<FTTEvent> Ev = {
			{ TEXT("sunny"),      TEXT("Sunny Day!"),          TEXT("Beautiful weather brings extra visitors."),         0.f, 0.f, 1.4f, 1.0f, 1.0f, 0.1f, 20.f },
			{ TEXT("rain"),       TEXT("Rainy Day"),           TEXT("Everyone needs the restroom! Rush hour!"),          0.f, 0.f, 1.8f, 0.8f, 1.2f, 0.0f, 18.f },
			{ TEXT("festival"),   TEXT("Street Festival!"),    TEXT("A festival nearby brings a crowd! Big tips too."),  0.f, 20.f, 2.0f, 1.5f, 0.8f, 0.2f, 12.f },
			{ TEXT("inspection"), TEXT("Health Inspection!"),  TEXT("Inspector is here. Keep it clean or lose stars!"),  0.f, 0.f, 0.5f, 0.5f, 0.0f, -0.5f, 8.f },
			{ TEXT("viral"),      TEXT("Going Viral!"),        TEXT("An influencer posted about you! Customers flock!"), 0.f, 0.f, 2.2f, 1.3f, 0.7f, 0.3f, 8.f },
			{ TEXT("pipeburst"),  TEXT("Pipe Burst!"),         TEXT("A pipe burst! Extra mess everywhere."),             0.f, -15.f, 1.0f, 0.8f, 2.0f, -0.3f, 7.f },
			{ TEXT("supply"),     TEXT("Supply Shortage"),     TEXT("Supplies cost extra today."),                       0.f, -10.f, 0.8f, 0.9f, 1.0f, 0.0f, 6.f },
			{ TEXT("celebrity"),  TEXT("Celebrity Visit!"),    TEXT("A celebrity stops by! Huge tips if satisfied."),    0.f, 0.f, 0.7f, 2.5f, 0.5f, 0.4f, 5.f },
			{ TEXT("cold"),       TEXT("Cold Snap"),           TEXT("Freezing weather. Fewer customers but patient."),  0.f, 0.f, 0.6f, 1.0f, 0.9f, 0.1f, 8.f },
			{ TEXT("bonus"),      TEXT("Lucky Day!"),          TEXT("Everything goes right! Bonus cash and happy customers."), 0.f, 30.f, 1.3f, 1.4f, 0.6f, 0.3f, 4.f },
		};
		return Ev;
	}

	inline const TArray<FTTAchievement>& Achievements()
	{
		static const TArray<FTTAchievement> Ach = {
			{ TEXT("first_clean"),  TEXT("Squeaky Clean"),     TEXT("Clean your first stall"),              TEXT("star"),    1 },
			{ TEXT("ten_clean"),    TEXT("Scrub Master"),       TEXT("Clean 10 stalls"),                     TEXT("star"),    10 },
			{ TEXT("fifty_clean"),  TEXT("Hygiene Hero"),       TEXT("Clean 50 stalls"),                     TEXT("star"),    50 },
			{ TEXT("hundred_served"), TEXT("Century Club"),     TEXT("Serve 100 customers"),                 TEXT("trophy"),  100 },
			{ TEXT("fivehundred_served"), TEXT("Toilet Titan"), TEXT("Serve 500 customers"),                 TEXT("trophy"),  500 },
			{ TEXT("thousand_cash"), TEXT("Money Talks"),       TEXT("Earn $1000 total"),                    TEXT("coin"),    1000 },
			{ TEXT("fivethousand_cash"), TEXT("Rolling in It"), TEXT("Earn $5000 total"),                    TEXT("coin"),    5000 },
			{ TEXT("five_stars"),   TEXT("Five Star Fame"),     TEXT("Reach 5-star reputation"),             TEXT("star"),    5 },
			{ TEXT("full_house"),   TEXT("Full House"),         TEXT("Have 6 stalls at once"),               TEXT("trophy"),  6 },
			{ TEXT("team_leader"),  TEXT("Team Leader"),        TEXT("Hire 4 cleaners"),                     TEXT("trophy"),  4 },
			{ TEXT("combo3"),       TEXT("Combo King"),         TEXT("Get a 3x cleaning combo"),             TEXT("star"),    3 },
			{ TEXT("combo5"),       TEXT("Combo Legend"),       TEXT("Get a 5x cleaning combo"),             TEXT("trophy"),  5 },
			{ TEXT("day10"),        TEXT("Veteran"),            TEXT("Survive 10 days"),                     TEXT("trophy"),  10 },
			{ TEXT("day30"),        TEXT("Tycoon"),             TEXT("Survive 30 days"),                     TEXT("trophy"),  30 },
			{ TEXT("no_loss_day"),  TEXT("Perfect Day"),        TEXT("Finish a day with zero lost customers"), TEXT("star"),  0 },
			{ TEXT("vip_served"),   TEXT("VIP Treatment"),      TEXT("Serve 10 VIPs"),                       TEXT("trophy"),  10 },
		};
		return Ach;
	}

	inline const TArray<FTTChallenge>& DailyChallengePool()
	{
		static const TArray<FTTChallenge> Pool = {
			{ TEXT("Serve 15 customers today"),        15, 40.f,  TEXT("serve") },
			{ TEXT("Serve 25 customers today"),        25, 70.f,  TEXT("serve") },
			{ TEXT("Clean 8 stalls today"),             8, 35.f,  TEXT("clean") },
			{ TEXT("Clean 15 stalls today"),           15, 60.f,  TEXT("clean") },
			{ TEXT("Earn $80 in fees today"),          80, 30.f,  TEXT("earn") },
			{ TEXT("Earn $150 in fees today"),        150, 55.f,  TEXT("earn") },
			{ TEXT("Lose no customers today"),          0, 50.f,  TEXT("nolost") },
			{ TEXT("Get a 3x combo"),                   3, 45.f,  TEXT("combo") },
			{ TEXT("Serve 5 VIPs or Influencers"),      5, 65.f,  TEXT("special") },
			{ TEXT("Keep all stalls clean for 30s"),   30, 55.f,  TEXT("allclean") },
		};
		return Pool;
	}

	// Reputation tier thresholds
	inline const TCHAR* ReputationTier(float Rep)
	{
		if (Rep >= 4.8f) return TEXT("LEGENDARY");
		if (Rep >= 4.3f) return TEXT("PREMIUM");
		if (Rep >= 3.5f) return TEXT("POPULAR");
		if (Rep >= 2.5f) return TEXT("AVERAGE");
		if (Rep >= 1.5f) return TEXT("STRUGGLING");
		return TEXT("INFAMOUS");
	}

	inline FLinearColor ReputationTierColor(float Rep)
	{
		if (Rep >= 4.8f) return FLinearColor(1.0f, 0.84f, 0.0f);   // gold
		if (Rep >= 4.3f) return FLinearColor(0.75f, 0.45f, 1.0f);  // purple
		if (Rep >= 3.5f) return FLinearColor(0.3f, 0.85f, 0.5f);   // green
		if (Rep >= 2.5f) return FLinearColor(0.5f, 0.7f, 1.0f);    // blue
		if (Rep >= 1.5f) return FLinearColor(1.0f, 0.65f, 0.2f);   // orange
		return FLinearColor(0.9f, 0.25f, 0.25f);                    // red
	}

	inline ETTSeason SeasonForDay(int32 Day)
	{
		const int32 DayInYear = (Day - 1) % 120; // 30 days per season
		if (DayInYear < 30) return ETTSeason::Spring;
		if (DayInYear < 60) return ETTSeason::Summer;
		if (DayInYear < 90) return ETTSeason::Autumn;
		return ETTSeason::Winter;
	}

	inline const TCHAR* SeasonName(ETTSeason S)
	{
		switch (S) {
		case ETTSeason::Spring: return TEXT("Spring");
		case ETTSeason::Summer: return TEXT("Summer");
		case ETTSeason::Autumn: return TEXT("Autumn");
		case ETTSeason::Winter: return TEXT("Winter");
		default: return TEXT("Spring");
		}
	}

	inline float SeasonSpawnMul(ETTSeason S)
	{
		switch (S) {
		case ETTSeason::Spring: return 1.0f;
		case ETTSeason::Summer: return 1.3f;
		case ETTSeason::Autumn: return 0.9f;
		case ETTSeason::Winter: return 0.7f;
		default: return 1.0f;
		}
	}

	inline FLinearColor SeasonTint(ETTSeason S)
	{
		switch (S) {
		case ETTSeason::Spring: return FLinearColor(0.85f, 1.0f, 0.85f, 0.08f);
		case ETTSeason::Summer: return FLinearColor(1.0f, 0.95f, 0.75f, 0.06f);
		case ETTSeason::Autumn: return FLinearColor(1.0f, 0.8f, 0.5f, 0.1f);
		case ETTSeason::Winter: return FLinearColor(0.8f, 0.9f, 1.0f, 0.12f);
		default: return FLinearColor::White;
		}
	}

	// Rush hour: multiplier for spawn rate based on day progress (0..1)
	inline float RushHourMul(float DayProgress)
	{
		// Morning rush 0.1-0.25, lunch rush 0.4-0.55, evening rush 0.7-0.85
		if (DayProgress > 0.1f && DayProgress < 0.25f) return 1.6f;
		if (DayProgress > 0.4f && DayProgress < 0.55f) return 1.8f;
		if (DayProgress > 0.7f && DayProgress < 0.85f) return 1.5f;
		if (DayProgress > 0.3f && DayProgress < 0.38f) return 0.6f; // quiet mid-morning
		if (DayProgress > 0.6f && DayProgress < 0.65f) return 0.5f; // quiet afternoon
		return 1.0f;
	}

	constexpr float CharacterYawOffset = -90.f;
	constexpr float ToiletYaw = 90.f;
	constexpr float CarYaw = 0.f;
	constexpr float StartingCash = 75.f;
	constexpr float StallPrice = 80.f;
	constexpr int32 MaxStalls = 6;
	constexpr int32 MaxQueue = 8;
	constexpr float DayLengthSeconds = 90.f;
	constexpr float SupplyCostPerDay = 5.f;     // daily supply cost per stall
	constexpr float SupplyDecayPerStall = 0.0015f; // supplies drained per second, per stall
	constexpr float MarketingBaseCost = 25.f;   // base cost for marketing boost
	constexpr float MarketingDuration = 30.f;   // seconds of boosted customers
	constexpr int32 MarketingMaxLevel = 5;      // marketing level cap
	constexpr float ComboWindow = 4.f;          // seconds to chain combo
	constexpr float PrestigeMinDays = 20;       // minimum days before prestige
}

// Tints a mesh that uses the engine's BasicShapeMaterial.
inline UMaterialInstanceDynamic* TTTint(UStaticMeshComponent* Mesh, const FLinearColor& Color, UMaterialInstanceDynamic* Existing = nullptr)
{
	UMaterialInstanceDynamic* Mat = Existing ? Existing : Mesh->CreateAndSetMaterialInstanceDynamic(0);
	if (Mat) Mat->SetVectorParameterValue(TEXT("Color"), Color);
	return Mat;
}

// Loads an imported Kenney model (CC0) from /Game/Models.
inline UStaticMesh* TTMesh(const FString& Name, bool bCharacter = false)
{
	const FString Folder = bCharacter ? TEXT("Characters") : TEXT("Furniture");
	return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Models/%s/%s.%s"), *Folder, *Name, *Name));
}

// Scales a mesh to a target height and stands it on the ground (BaseZ is the parent's height above the floor, negative to lower).
inline void TTFit(UStaticMeshComponent* C, UStaticMesh* M, float TargetHeight, float BaseZ = 0.f, float WidthMul = 1.f)
{
	if (!C || !M) return;
	C->SetStaticMesh(M);
	const FBox Box = M->GetBoundingBox();
	const FVector Size = Box.GetSize();
	if (Size.Z < KINDA_SMALL_NUMBER) return;
	const float S = TargetHeight / Size.Z;
	const FVector Center = Box.GetCenter();
	C->SetRelativeScale3D(FVector(S * WidthMul, S * WidthMul, S));
	C->SetRelativeLocation(FVector(-Center.X * S * WidthMul, -Center.Y * S * WidthMul, BaseZ - Box.Min.Z * S));
	C->SetCollisionProfileName(TEXT("NoCollision"));
}

// One-shot UI/gameplay sound from /Game/Audio (CC0 Kenney sounds and our own generated effects).
inline void TTPlay(UWorld* World, const TCHAR* Name, float Volume = 1.f)
{
	if (!World) return;
	if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/%s.%s"), Name, Name)))
		UGameplayStatics::PlaySound2D(World, S, Volume);
}

// ---- People: 12 Mini Characters (CC0) x 24 recolored palettes x 4 ages x accessories.
struct FTTLook
{
	int32 Model = 0;  // 0..11
	int32 Pal = 0;    // 0..23, recolors hair, clothes, shoes and skin
	int32 Age = 2;    // 0 child, 1 teen, 2 adult, 3 elder
	int32 Acc = 0;    // 0 none, 1 cap, 2 beanie, 3 cane
	int32 Key() const { return Model + 12 * (Pal + 24 * (Age + 4 * Acc)); }
};

inline UStaticMesh* TTPerson(int32 Model)
{
	static const TCHAR* Names[12] = { TEXT("female-a"), TEXT("female-b"), TEXT("female-c"), TEXT("female-d"), TEXT("female-e"), TEXT("female-f"),
		TEXT("male-a"), TEXT("male-b"), TEXT("male-c"), TEXT("male-d"), TEXT("male-e"), TEXT("male-f") };
	const FString N = FString::Printf(TEXT("character-%s"), Names[FMath::Clamp(Model, 0, 11)]);
	return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Models/People/%s.%s"), *N, *N));
}

// Dresses a visual component as a person and adds the cap / beanie / cane. BaseZ is the floor height relative to the owner.
inline void TTApplyLook(AActor* Owner, UStaticMeshComponent* Visual, const FTTLook& L, float BaseZ)
{
	FRandomStream R(L.Key() * 7919 + 13);
	static const float AgeHeight[4] = { 92.f, 122.f, 150.f, 138.f };
	const float H = AgeHeight[FMath::Clamp(L.Age, 0, 3)] + R.FRandRange(-7.f, 7.f);
	const float Width = (L.Age == 0 ? 1.f : 0.9f + R.FRand() * 0.28f);
	TTFit(Visual, TTPerson(L.Model), H, BaseZ, Width);

	const FString PalName = FString::Printf(TEXT("pal_%02d"), FMath::Clamp(L.Pal, 0, 23));
	if (UTexture* Tex = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/Models/Palettes/%s.%s"), *PalName, *PalName)))
	{
		if (UMaterialInstanceDynamic* M = Visual->CreateAndSetMaterialInstanceDynamic(0))
			M->SetTextureParameterValue(TEXT("DiffuseColorMap"), Tex);
	}

	UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Sph = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* Basic = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	// Parts attach to the Visual (not the root) so hats/canes follow the walking
	// sway and bob. The desired root-space transform is converted into Visual's
	// scaled local space, which TTFit set up above.
	const FVector VisRel = Visual->GetRelativeLocation();
	const FVector VisScale = Visual->GetRelativeScale3D();
	auto AddPart = [&](UStaticMesh* Mesh, FVector Loc, FVector Scale, FLinearColor Color)
	{
		UStaticMeshComponent* P = NewObject<UStaticMeshComponent>(Owner);
		P->SetStaticMesh(Mesh);
		P->SetMaterial(0, Basic);
		P->SetupAttachment(Visual);
		P->RegisterComponent();
		P->SetRelativeLocation(FVector(
			(Loc.X - VisRel.X) / VisScale.X,
			(Loc.Y - VisRel.Y) / VisScale.Y,
			(Loc.Z - VisRel.Z) / VisScale.Z));
		P->SetRelativeScale3D(FVector(Scale.X / VisScale.X, Scale.Y / VisScale.Y, Scale.Z / VisScale.Z));
		P->SetCollisionProfileName(TEXT("NoCollision"));
		if (UMaterialInstanceDynamic* MM = P->CreateAndSetMaterialInstanceDynamic(0)) MM->SetVectorParameterValue(TEXT("Color"), Color);
	};

	const float Top = BaseZ + H;
	const float HeadR = H * 0.22f;
	const FLinearColor HatColor = FLinearColor::MakeFromHSV8((uint8)R.RandRange(0, 255), (uint8)R.RandRange(120, 230), (uint8)R.RandRange(110, 230));
	if (L.Acc == 1) // cap with a brim in front of the face
	{
		AddPart(Cyl, FVector(0.f, 0.f, Top - H * 0.035f), FVector(HeadR * 2.1f / 100.f, HeadR * 2.1f / 100.f, H * 0.07f / 100.f), HatColor);
		AddPart(Cyl, FVector(0.f, HeadR * 1.15f, Top - H * 0.07f), FVector(HeadR * 1.7f / 100.f, HeadR * 1.3f / 100.f, H * 0.015f / 100.f), HatColor);
	}
	else if (L.Acc == 2) // beanie
	{
		AddPart(Sph, FVector(0.f, 0.f, Top - H * 0.06f), FVector(HeadR * 2.0f / 100.f, HeadR * 2.0f / 100.f, H * 0.17f / 100.f), HatColor);
	}
	else if (L.Acc == 3) // walking cane
	{
		AddPart(Cyl, FVector(Width * H * 0.2f, H * 0.04f, BaseZ + H * 0.25f), FVector(0.03f, 0.03f, H * 0.5f / 100.f), FLinearColor(0.35f, 0.22f, 0.1f));
	}
}
