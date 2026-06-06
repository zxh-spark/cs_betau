#include "CSBetauHUD.h"

#include "CSBetauFPSCharacter.h"
#include "CSBetauPlayerController.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

void ACSBetauHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	const float CenterX = Canvas->ClipX * 0.5f;
	const float CenterY = Canvas->ClipY * 0.5f;
	const ACSBetauPlayerController* CSController = Cast<ACSBetauPlayerController>(GetOwningPlayerController());

	if (CSController && CSController->GetMenuMode() == ECSBetauMenuMode::MainMenu)
	{
		DrawMainMenu(Canvas->ClipX, Canvas->ClipY);
		return;
	}

	float Spread = 10.0f;
	float HitAlpha = 0.0f;

	if (const ACSBetauFPSCharacter* Character = Cast<ACSBetauFPSCharacter>(GetOwningPawn()))
	{
		Spread = Character->GetCrosshairSpread();
		HitAlpha = Character->GetHitMarkerAlpha();
	}

	DrawCrosshair(CenterX, CenterY, Spread, HitAlpha);
	DrawStatus(Canvas->ClipX, Canvas->ClipY);

	if (CSController && CSController->GetMenuMode() == ECSBetauMenuMode::Settings)
	{
		DrawSettingsMenu(Canvas->ClipX, Canvas->ClipY);
	}
}

void ACSBetauHUD::DrawCrosshair(float CenterX, float CenterY, float Spread, float Alpha)
{
	const FLinearColor CrosshairColor(0.92f, 0.96f, 0.92f, 0.86f);
	const float Length = 8.0f;
	const float Thickness = 1.5f;

	DrawRect(CrosshairColor, CenterX - Spread - Length, CenterY - Thickness * 0.5f, Length, Thickness);
	DrawRect(CrosshairColor, CenterX + Spread, CenterY - Thickness * 0.5f, Length, Thickness);
	DrawRect(CrosshairColor, CenterX - Thickness * 0.5f, CenterY - Spread - Length, Thickness, Length);
	DrawRect(CrosshairColor, CenterX - Thickness * 0.5f, CenterY + Spread, Thickness, Length);

	if (Alpha > 0.0f)
	{
		const FLinearColor HitColor(1.0f, 0.92f, 0.70f, Alpha);
		const float Size = 11.0f;
		DrawLine(CenterX - Size, CenterY - Size, CenterX - 3.0f, CenterY - 3.0f, HitColor, 2.0f);
		DrawLine(CenterX + Size, CenterY - Size, CenterX + 3.0f, CenterY - 3.0f, HitColor, 2.0f);
		DrawLine(CenterX - Size, CenterY + Size, CenterX - 3.0f, CenterY + 3.0f, HitColor, 2.0f);
		DrawLine(CenterX + Size, CenterY + Size, CenterX + 3.0f, CenterY + 3.0f, HitColor, 2.0f);
	}
}

void ACSBetauHUD::DrawStatus(float CanvasWidth, float CanvasHeight)
{
	const ACSBetauFPSCharacter* Character = Cast<ACSBetauFPSCharacter>(GetOwningPawn());
	if (!Character)
	{
		return;
	}

	const FString AmmoText = FString::Printf(TEXT("%02d / %02d"), Character->GetCurrentAmmo(), Character->GetReserveAmmo());
	const FString ModeText = Character->IsReloadingWeapon() ? TEXT("RELOAD") : (Character->IsAimingWeapon() ? TEXT("ADS") : TEXT("RIFLE"));
	const FLinearColor TextColor(0.92f, 0.88f, 0.76f, 0.95f);
	const FLinearColor ShadowColor(0.0f, 0.0f, 0.0f, 0.65f);

	FCanvasTextItem AmmoShadow(FVector2D(CanvasWidth - 178.0f, CanvasHeight - 78.0f), FText::FromString(AmmoText), GEngine->GetLargeFont(), ShadowColor);
	AmmoShadow.Scale = FVector2D(1.1f, 1.1f);
	Canvas->DrawItem(AmmoShadow);

	FCanvasTextItem AmmoItem(FVector2D(CanvasWidth - 180.0f, CanvasHeight - 80.0f), FText::FromString(AmmoText), GEngine->GetLargeFont(), TextColor);
	AmmoItem.Scale = FVector2D(1.1f, 1.1f);
	Canvas->DrawItem(AmmoItem);

	FCanvasTextItem ModeItem(FVector2D(CanvasWidth - 178.0f, CanvasHeight - 116.0f), FText::FromString(ModeText), GEngine->GetSmallFont(), FLinearColor(0.76f, 0.86f, 0.90f, 0.90f));
	Canvas->DrawItem(ModeItem);
}

void ACSBetauHUD::DrawMainMenu(float CanvasWidth, float CanvasHeight)
{
	const ACSBetauPlayerController* CSController = Cast<ACSBetauPlayerController>(GetOwningPlayerController());
	const int32 Selection = CSController ? CSController->GetMainMenuSelection() : 0;

	DrawRect(FLinearColor(0.02f, 0.025f, 0.026f, 0.88f), 0.0f, 0.0f, CanvasWidth, CanvasHeight);
	DrawRect(FLinearColor(0.76f, 0.55f, 0.26f, 0.18f), 0.0f, CanvasHeight * 0.64f, CanvasWidth, CanvasHeight * 0.08f);

	const float Left = CanvasWidth * 0.13f;
	const float Top = CanvasHeight * 0.18f;
	DrawTextLine(TEXT("CS BETAU"), Left, Top, FLinearColor(0.95f, 0.82f, 0.54f, 1.0f), 1.65f, true);
	DrawTextLine(TEXT("UNREAL 5.4 TRAINING BUILD"), Left + 4.0f, Top + 72.0f, FLinearColor(0.74f, 0.78f, 0.78f, 0.92f), 1.0f, false);

	const FString Items[] = { TEXT("START TRAINING"), TEXT("SETTINGS") };
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const float Y = Top + 155.0f + Index * 48.0f;
		const bool bSelected = Index == Selection;
		if (bSelected)
		{
			DrawRect(FLinearColor(0.93f, 0.72f, 0.35f, 0.18f), Left - 18.0f, Y - 7.0f, 330.0f, 34.0f);
		}

		DrawTextLine(FString::Printf(TEXT("%s%s"), bSelected ? TEXT("> ") : TEXT("  "), *Items[Index]), Left, Y, bSelected ? FLinearColor(1.0f, 0.88f, 0.55f, 1.0f) : FLinearColor(0.82f, 0.84f, 0.82f, 0.92f), 1.05f, false);
	}

	DrawTextLine(TEXT("ENTER  Select     UP/DOWN  Navigate     P  Settings"), Left, CanvasHeight - 92.0f, FLinearColor(0.62f, 0.67f, 0.66f, 0.92f), 0.9f, false);
}

void ACSBetauHUD::DrawSettingsMenu(float CanvasWidth, float CanvasHeight)
{
	const ACSBetauPlayerController* CSController = Cast<ACSBetauPlayerController>(GetOwningPlayerController());
	if (!CSController)
	{
		return;
	}

	const float PanelX = 38.0f;
	const float PanelY = 50.0f;
	const float PanelW = FMath::Min(520.0f, CanvasWidth * 0.42f);
	const float PanelH = CanvasHeight - 100.0f;

	DrawRect(FLinearColor(0.015f, 0.018f, 0.018f, 0.82f), PanelX, PanelY, PanelW, PanelH);
	DrawRect(FLinearColor(0.92f, 0.72f, 0.36f, 0.82f), PanelX, PanelY, 4.0f, PanelH);
	DrawTextLine(TEXT("SETTINGS"), PanelX + 26.0f, PanelY + 24.0f, FLinearColor(0.96f, 0.82f, 0.54f, 1.0f), 1.2f, true);
	DrawTextLine(TEXT("Preview updates live on the weapon model."), PanelX + 28.0f, PanelY + 78.0f, FLinearColor(0.70f, 0.74f, 0.72f, 0.95f), 0.82f, false);

	const int32 Selected = CSController->GetSettingsSelection();
	const int32 Count = CSController->GetSettingsOptionCount();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Y = PanelY + 128.0f + Index * 36.0f;
		const bool bSelected = Index == Selected;
		if (bSelected)
		{
			DrawRect(FLinearColor(0.88f, 0.67f, 0.31f, 0.22f), PanelX + 18.0f, Y - 6.0f, PanelW - 36.0f, 28.0f);
		}

		const FLinearColor LabelColor = bSelected ? FLinearColor(1.0f, 0.88f, 0.56f, 1.0f) : FLinearColor(0.80f, 0.83f, 0.80f, 0.92f);
		const FString Prefix = bSelected ? TEXT("> ") : TEXT("  ");
		DrawTextLine(Prefix + CSController->GetSettingsLabel(Index), PanelX + 30.0f, Y, LabelColor, 0.86f, false);
		DrawTextLine(TEXT("< ") + CSController->GetSettingsValue(Index) + TEXT(" >"), PanelX + PanelW - 174.0f, Y, LabelColor, 0.86f, false);
	}

	DrawTextLine(TEXT("P/Esc  Close     Up/Down  Select     Left/Right  Adjust     R  Reset view"), PanelX + 26.0f, PanelY + PanelH - 52.0f, FLinearColor(0.68f, 0.72f, 0.70f, 0.95f), 0.74f, false);
}

void ACSBetauHUD::DrawTextLine(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale, bool bLargeFont)
{
	if (!Canvas || !GEngine)
	{
		return;
	}

	UFont* Font = bLargeFont ? GEngine->GetLargeFont() : GEngine->GetSmallFont();
	FCanvasTextItem Shadow(FVector2D(X + 2.0f, Y + 2.0f), FText::FromString(Text), Font, FLinearColor(0.0f, 0.0f, 0.0f, Color.A * 0.65f));
	Shadow.Scale = FVector2D(Scale, Scale);
	Canvas->DrawItem(Shadow);

	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), Font, Color);
	Item.Scale = FVector2D(Scale, Scale);
	Canvas->DrawItem(Item);
}
