#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CSBetauHUD.generated.h"

UCLASS()
class CSBETAUUE_API ACSBetauHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawCrosshair(float CenterX, float CenterY, float Spread, float Alpha);
	void DrawStatus(float CanvasWidth, float CanvasHeight);
	void DrawMainMenu(float CanvasWidth, float CanvasHeight);
	void DrawSettingsMenu(float CanvasWidth, float CanvasHeight);
	void DrawTextLine(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale = 1.0f, bool bLargeFont = false);
};
