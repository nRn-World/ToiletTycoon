#include "TTStall.h"
#include "TTTypes.h"
#include "UObject/ConstructorHelpers.h"

ATTStall::ATTStall()
{
	PrimaryActorTick.bCanEverTick = false;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cyl(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	// Unscaled root so the platform, bowl and partitions can each have their own scale.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	auto MakePart = [&](const TCHAR* Name, UStaticMesh* Mesh, FVector Loc, FVector Scale, const TCHAR* Collision)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(RootComponent);
		if (Mesh) C->SetStaticMesh(Mesh);
		if (Mat.Succeeded()) C->SetMaterial(0, Mat.Object);
		C->SetRelativeLocation(Loc);
		C->SetRelativeScale3D(Scale);
		C->SetCollisionProfileName(Collision);
		return C;
	};

	UStaticMesh* CubeMesh = Cube.Succeeded() ? Cube.Object : nullptr;
	UStaticMesh* CylMesh = Cyl.Succeeded() ? Cyl.Object : nullptr;
	Body = MakePart(TEXT("Body"), CubeMesh, FVector(0.f, 0.f, 0.f), FVector(2.4f, 2.6f, 0.15f), TEXT("BlockAll"));
	Bowl = MakePart(TEXT("Bowl"), CylMesh, FVector(0.f, -60.f, 0.f), FVector(1.f), TEXT("NoCollision"));
	WallL = MakePart(TEXT("WallL"), CubeMesh, FVector(-120.f, 0.f, 70.f), FVector(0.08f, 2.6f, 1.4f), TEXT("BlockAll"));
	WallR = MakePart(TEXT("WallR"), CubeMesh, FVector(120.f, 0.f, 70.f), FVector(0.08f, 2.6f, 1.4f), TEXT("BlockAll"));
	WallBack = MakePart(TEXT("WallBack"), CubeMesh, FVector(0.f, -130.f, 70.f), FVector(2.4f, 0.08f, 1.4f), TEXT("BlockAll"));
}

void ATTStall::BeginPlay()
{
	Super::BeginPlay();
	BodyMat = TTTint(Body, FLinearColor::White);
	TTFit(Bowl, TTMesh(TEXT("toilet")), 85.f, 15.f);
	Bowl->SetRelativeRotation(FRotator(0.f, TTData::ToiletYaw, 0.f));
	// Cubicle partitions use the unlit flat material so they stay bright and cartoon-clean.
	UMaterialInterface* Flat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Flat.M_Flat"));
	for (UStaticMeshComponent* W : { WallL, WallR, WallBack })
	{
		if (Flat) W->SetMaterial(0, Flat);
		if (UMaterialInstanceDynamic* D = W->CreateAndSetMaterialInstanceDynamic(0)) D->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.93f, 0.86f, 0.7f));
	}
	Refresh();
}

void ATTStall::EndUse(bool bLeftMess)
{
	bOccupied = false;
	bReserved = false;
	Cleanliness = FMath::Clamp(Cleanliness - FMath::FRandRange(0.12f, 0.25f), 0.f, 1.f);
	if (bLeftMess || Cleanliness < 0.25f) bDirty = true;
	Refresh();
}

void ATTStall::Clean()
{
	bDirty = false;
	Cleanliness = 1.f;
	Refresh();
}

void ATTStall::Refresh()
{
	FLinearColor C(0.35f, 0.85f, 0.55f);                       // free
	if (bDirty) C = FLinearColor(0.55f, 0.32f, 0.12f);         // needs cleaning
	else if (bOccupied) C = FLinearColor(0.96f, 0.62f, 0.04f); // in use
	else if (bReserved) C = FLinearColor(0.4f, 0.6f, 0.9f);    // someone is on the way
	if (BodyMat) BodyMat->SetVectorParameterValue(TEXT("Color"), C);
}
