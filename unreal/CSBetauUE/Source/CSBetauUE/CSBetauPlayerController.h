#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CSBetauPlayerController.generated.h"

UENUM()
enum class ECSBetauMenuMode : uint8
{
	MainMenu,
	Playing,
	Settings
};

UCLASS()
class CSBETAUUE_API ACSBetauPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ACSBetauPlayerController();

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;

	ECSBetauMenuMode GetMenuMode() const { return MenuMode; }
	int32 GetMainMenuSelection() const { return MainMenuSelection; }
	int32 GetBotCount() const { return BotCount; }
	int32 GetSettingsSelection() const { return SettingsSelection; }
	int32 GetSettingsOptionCount() const;
	FString GetSettingsLabel(int32 Index) const;
	FString GetSettingsValue(int32 Index) const;
	FString GetCurrentMapName() const;
	bool HasGameStarted() const { return bGameStarted; }

private:
	ECSBetauMenuMode MenuMode = ECSBetauMenuMode::MainMenu;
	int32 MainMenuSelection = 0;
	int32 SettingsSelection = 0;
	int32 BotCount = 5;
	int32 SelectedMapIndex = 0;
	bool bGameStarted = false;

	FVector ViewmodelLocation = FVector(18.0f, 12.0f, -44.0f);
	FRotator ViewmodelRotation = FRotator(0.0f, 96.0f, -3.0f);
	float ViewmodelScale = 0.60f;

	void SetMenuMode(ECSBetauMenuMode NewMode);
	void ApplyMenuInputMode();
	void ApplySettingsToWorld();
	void LoadSavedSettings();
	void SaveCurrentSettings() const;
	void StartGame();
	void ToggleSettings();
	void MenuAccept();
	void MenuBack();
	void MenuUp();
	void MenuDown();
	void MenuLeft();
	void MenuRight();
	void ResetSelectedSetting();
	void AdjustSelectedSetting(float Direction);
};
