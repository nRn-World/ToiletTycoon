#include "TTHUD.h"
#include "TTGameMode.h"
#include "TTPlayer.h"
#include "TTTypes.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"

static FLinearColor SRGB(int32 R, int32 G, int32 B, int32 A = 255) { return FLinearColor::FromSRGBColor(FColor((uint8)R, (uint8)G, (uint8)B, (uint8)A)); }

void ATTHUD::Button(const FString& Label, const FName& Id, float X, float Y, float W, float H, bool bEnabled)
{
	// Bright, candy-coloured buttons like an idle tycoon: one colour per action, grey when unaffordable.
	FLinearColor Base = SRGB(247, 148, 29);
	if (Id == "Build") Base = SRGB(52, 168, 83);
	else if (Id == "Hire") Base = SRGB(41, 121, 226);
	else if (Id == "Upgrade") Base = SRGB(142, 84, 214);
	else if (Id == "Start") Base = SRGB(52, 168, 83);
	if (!bEnabled) Base = SRGB(120, 126, 138);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.25f), X + 3.f, Y + 6.f, W, H);          // soft drop shadow
	DrawRect(Base * 0.55f, X, Y + 5.f, W, H);   // darker base for a pressed-button depth
	DrawRect(Base, X, Y, W, H - 2.f);
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.28f), X, Y, W, (H - 2.f) * 0.45f);       // glossy highlight
	float TW = 0.f, TH = 0.f;
	GetTextSize(Label, TW, TH, GEngine->GetLargeFont(), 0.9f);
	DrawText(Label, FLinearColor::White, X + (W - TW) * 0.5f, Y + (H - TH) * 0.5f - 1.f, GEngine->GetLargeFont(), 0.9f);
	AddHitBox(FVector2D(X, Y), FVector2D(W, H), Id, true, 10);
}

void ATTHUD::NotifyHitBoxClick(FName BoxName)
{
	ATTGameMode* GM = GetWorld()->GetAuthGameMode<ATTGameMode>();
	if (!GM) return;
	TTPlay(GetWorld(), TEXT("sfx_click"));
	if (BoxName == "Start") GM->StartGame();
	else if (BoxName == "Build") GM->BuyStall();
	else if (BoxName == "Hire") GM->HireEmployee();
	else if (BoxName == "Upgrade") GM->UpgradeComfort();
	else if (BoxName == "FeeUp") GM->AdjustFee(0.25f);
	else if (BoxName == "FeeDown") GM->AdjustFee(-0.25f);
}

void ATTHUD::DrawHUD()
{
	Super::DrawHUD();
	ATTGameMode* GM = GetWorld()->GetAuthGameMode<ATTGameMode>();
	if (!GM || !Canvas) return;
	UFont* Font = GEngine->GetLargeFont();
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;

	if (!GM->bStarted)
	{
		DrawRect(FLinearColor(0.01f, 0.02f, 0.04f, 0.9f), 0.f, 0.f, W, H);
		if (UTexture2D* Logo = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/icon_512.icon_512")))
			DrawTexture(Logo, W * 0.5f - 64.f, H * 0.14f, 128.f, 128.f, 0.f, 0.f, 1.f, 1.f, FLinearColor::White, BLEND_Translucent);
		const FString Title = TEXT("TOILET TYCOON");
		float TW = 0.f, TH = 0.f;
		GetTextSize(Title, TW, TH, Font, 3.2f);
		DrawText(Title, FLinearColor(0.93f, 0.78f, 0.45f), (W - TW) * 0.5f, H * 0.34f, Font, 3.2f);
		const FString Sub = TEXT("R E S T R O O M   E M P I R E");
		GetTextSize(Sub, TW, TH, Font, 1.1f);
		DrawText(Sub, FLinearColor(0.93f, 0.78f, 0.45f, 0.8f), (W - TW) * 0.5f, H * 0.34f + 92.f, Font, 1.1f);
		Button(GM->Day > 1 ? TEXT("CONTINUE") : TEXT("START"), "Start", W * 0.5f - 130.f, H * 0.55f, 260.f, 64.f, true);
		DrawText(TEXT("Move: WASD or tap/click the floor    Clean: stand next to a dirty stall"),
			FLinearColor(1.f, 1.f, 1.f, 0.6f), W * 0.5f - 330.f, H * 0.55f + 100.f, Font, 0.85f);
		return;
	}

	DrawRect(SRGB(235, 120, 20, 245), 0.f, 0.f, W, 70.f);
	DrawRect(SRGB(255, 255, 255, 40), 0.f, 0.f, W, 28.f);
	const FString Top = FString::Printf(TEXT("$%.2f     Day %d     Rating %.1f / 5     Fee $%.2f     Stalls %d/%d     Cleaners %d     Queue %d/%d     Served %d     Lost %d"),
		GM->Cash, GM->Day, GM->Reputation, GM->Fee, GM->Stalls.Num(), TTData::MaxStalls, GM->Employees, GM->Queue.Num(), TTData::MaxQueue, GM->Served, GM->Lost);
	DrawText(Top, FLinearColor::White, 24.f, 20.f, Font, 1.0f);

	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.25f), 0.f, 66.f, W, 4.f);
	DrawRect(FLinearColor(1.f, 0.95f, 0.5f), 0.f, 66.f, W * (GM->DayTime / TTData::DayLengthSeconds), 4.f);

	if (GM->MessageTime > 0.f)
	{
		float MW = 0.f, MH = 0.f;
		GetTextSize(GM->Message, MW, MH, Font, 1.0f);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), 16.f, 82.f, MW + 24.f, MH + 14.f);
		DrawText(GM->Message, FLinearColor::White, 28.f, 89.f, Font, 1.0f);
	}

	if (ATTPlayer* P = Cast<ATTPlayer>(GetOwningPawn()))
	{
		if (P->bNearDirty && P->CleanProgress > 0.f)
		{
			const float BW = 320.f;
			const float X = W * 0.5f - BW * 0.5f;
			const float Y = H - 170.f;
			DrawText(TEXT("Cleaning..."), FLinearColor(1.f, 0.85f, 0.3f), X, Y - 34.f, Font, 1.0f);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X, Y, BW, 18.f);
			DrawRect(FLinearColor(1.f, 0.85f, 0.3f), X, Y, BW * P->CleanProgress, 18.f);
		}
	}

	// Action bar. Large touch-sized buttons along the bottom.
	const float BH = 64.f;
	const float BY = H - BH - 16.f;
	const float Gap = 12.f;
	const float BW = FMath::Min(230.f, (W - 6.f * Gap) / 5.f);
	float X = Gap;
	Button(FString::Printf(TEXT("Build $%d"), (int32)TTData::StallPrice), "Build", X, BY, BW, BH, GM->Cash >= TTData::StallPrice && GM->Stalls.Num() < TTData::MaxStalls); X += BW + Gap;
	Button(FString::Printf(TEXT("Hire $%d"), GM->HireCost()), "Hire", X, BY, BW, BH, GM->Cash >= GM->HireCost() && GM->Employees < 4); X += BW + Gap;
	Button(GM->Comfort >= 4 ? FString(TEXT("Max comfort")) : FString::Printf(TEXT("Upgrade $%d"), GM->UpgradeCost()), "Upgrade", X, BY, BW, BH, GM->Comfort < 4 && GM->Cash >= GM->UpgradeCost()); X += BW + Gap;
	Button(TEXT("Fee -"), "FeeDown", X, BY, BW, BH, true); X += BW + Gap;
	Button(TEXT("Fee +"), "FeeUp", X, BY, BW, BH, true);
}
