#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "TTHUD.generated.h"

UCLASS()
class ATTHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
	virtual void NotifyHitBoxClick(FName BoxName) override;

private:
	void Button(const FString& Label, const FName& Id, float X, float Y, float W, float H, bool bEnabled);
};
