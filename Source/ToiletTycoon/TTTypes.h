#pragma once
#include "CoreMinimal.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Components/AudioComponent.h"

// Customer archetypes, ported from the web game's CONFIG.CUSTOMER_TYPES.
struct FTTCustomerType
{
	const TCHAR* Name;
	FLinearColor Color;
	float MaxPrice;
	float Patience;     // seconds the customer waits in the queue
	float MessChance;   // chance the stall is left dirty
	float TipChance;
	float Weight;       // spawn weight
};

namespace TTData
{
	inline const TArray<FTTCustomerType>& CustomerTypes()
	{
		static const TArray<FTTCustomerType> Types = {
			{ TEXT("Student"),         FLinearColor(0.23f, 0.51f, 0.96f), 2.0f,  18.f, 0.15f, 0.05f, 30.f },
			{ TEXT("Office Worker"),   FLinearColor(0.28f, 0.33f, 0.41f), 3.5f,  12.f, 0.08f, 0.20f, 25.f },
			{ TEXT("Tourist"),         FLinearColor(0.06f, 0.73f, 0.51f), 4.5f,  25.f, 0.12f, 0.35f, 20.f },
			{ TEXT("Clean Freak"),     FLinearColor(0.02f, 0.71f, 0.83f), 5.0f,  15.f, 0.01f, 0.50f, 12.f },
			{ TEXT("Partygoer"),       FLinearColor(0.96f, 0.62f, 0.04f), 6.0f,  30.f, 0.60f, 0.25f, 10.f },
			{ TEXT("Impatient"),       FLinearColor(0.94f, 0.27f, 0.27f), 3.0f,   6.f, 0.10f, 0.10f, 10.f },
			{ TEXT("VIP"),             FLinearColor(0.55f, 0.36f, 0.96f), 15.0f, 15.f, 0.05f, 0.90f,  4.f },
		};
		return Types;
	}

	constexpr float CharacterYawOffset = -90.f; // Kenney characters face +Y
	constexpr float ToiletYaw = 90.f;
	constexpr float CarYaw = 0.f;
	constexpr float StartingCash = 75.f;
	constexpr float StallPrice = 80.f;
	constexpr int32 MaxStalls = 6;
	constexpr int32 MaxQueue = 8;
	constexpr float DayLengthSeconds = 90.f;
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
	auto AddPart = [&](UStaticMesh* Mesh, FVector Loc, FVector Scale, FLinearColor Color)
	{
		UStaticMeshComponent* P = NewObject<UStaticMeshComponent>(Owner);
		P->SetStaticMesh(Mesh);
		P->SetMaterial(0, Basic);
		P->SetupAttachment(Owner->GetRootComponent());
		P->RegisterComponent();
		P->SetRelativeLocation(Loc);
		P->SetRelativeScale3D(Scale);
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
