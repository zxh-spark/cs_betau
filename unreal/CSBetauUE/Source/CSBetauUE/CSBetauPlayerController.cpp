#include "CSBetauPlayerController.h"

#include "CSBetauFPSCharacter.h"
#include "CSBetauGameMode.h"
#include "CSBetauSettingsSave.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	constexpr int32 MainMenuItemCount = 2;
	constexpr int32 SettingsItemCount = 9;
	constexpr int32 MapCount = 1;
	constexpr int32 MaxBotCount = 12;
	constexpr float ViewmodelMoveStep = 2.0f;
	constexpr float ViewmodelRotationStep = 1.0f;
	constexpr float ViewmodelScaleStep = 0.02f;
	const FString SettingsSlotName = TEXT("CSBetauSettings");
	constexpr int32 SettingsUserIndex = 0;
}

ACSBetauPlayerController::ACSBetauPlayerController()
{
	bShowMouseCursor = false;
}

void ACSBetauPlayerController::BeginPlay()
{
	Super::BeginPlay();
	LoadSavedSettings();
	ApplySettingsToWorld();
	SetMenuMode(ECSBetauMenuMode::MainMenu);
}

void ACSBetauPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	check(InputComponent);
	InputComponent->BindKey(EKeys::P, IE_Pressed, this, &ACSBetauPlayerController::ToggleSettings);
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ACSBetauPlayerController::MenuAccept);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ACSBetauPlayerController::MenuBack);
	InputComponent->BindKey(EKeys::Up, IE_Pressed, this, &ACSBetauPlayerController::MenuUp);
	InputComponent->BindKey(EKeys::Down, IE_Pressed, this, &ACSBetauPlayerController::MenuDown);
	InputComponent->BindKey(EKeys::Left, IE_Pressed, this, &ACSBetauPlayerController::MenuLeft);
	InputComponent->BindKey(EKeys::Right, IE_Pressed, this, &ACSBetauPlayerController::MenuRight);
	FInputKeyBinding& ResetBinding = InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ACSBetauPlayerController::ResetSelectedSetting);
	ResetBinding.bConsumeInput = false;
}

void ACSBetauPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	ApplySettingsToWorld();
	ApplyMenuInputMode();
}

int32 ACSBetauPlayerController::GetSettingsOptionCount() const
{
	return SettingsItemCount;
}

FString ACSBetauPlayerController::GetSettingsLabel(int32 Index) const
{
	switch (Index)
	{
	case 0:
		return TEXT("Bots");
	case 1:
		return TEXT("Map");
	case 2:
		return TEXT("Weapon X");
	case 3:
		return TEXT("Weapon Y");
	case 4:
		return TEXT("Weapon Z");
	case 5:
		return TEXT("Weapon Scale");
	case 6:
		return TEXT("Weapon Pitch");
	case 7:
		return TEXT("Weapon Yaw");
	case 8:
		return TEXT("Weapon Roll");
	default:
		return TEXT("");
	}
}

FString ACSBetauPlayerController::GetSettingsValue(int32 Index) const
{
	switch (Index)
	{
	case 0:
		return FString::Printf(TEXT("%d"), BotCount);
	case 1:
		return GetCurrentMapName();
	case 2:
		return FString::Printf(TEXT("%.0f"), ViewmodelLocation.X);
	case 3:
		return FString::Printf(TEXT("%.0f"), ViewmodelLocation.Y);
	case 4:
		return FString::Printf(TEXT("%.0f"), ViewmodelLocation.Z);
	case 5:
		return FString::Printf(TEXT("%.2f"), ViewmodelScale);
	case 6:
		return FString::Printf(TEXT("%.0f"), ViewmodelRotation.Pitch);
	case 7:
		return FString::Printf(TEXT("%.0f"), ViewmodelRotation.Yaw);
	case 8:
		return FString::Printf(TEXT("%.0f"), ViewmodelRotation.Roll);
	default:
		return TEXT("");
	}
}

FString ACSBetauPlayerController::GetCurrentMapName() const
{
	return SelectedMapIndex == 0 ? TEXT("Dust Training") : TEXT("Dust Training");
}

void ACSBetauPlayerController::SetMenuMode(ECSBetauMenuMode NewMode)
{
	MenuMode = NewMode;
	ApplyMenuInputMode();
}

void ACSBetauPlayerController::ApplyMenuInputMode()
{
	const bool bMenuOpen = MenuMode != ECSBetauMenuMode::Playing;

	ResetIgnoreMoveInput();
	ResetIgnoreLookInput();
	if (bMenuOpen)
	{
		SetIgnoreMoveInput(true);
		SetIgnoreLookInput(true);
	}

	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());
}

void ACSBetauPlayerController::ApplySettingsToWorld()
{
	if (ACSBetauFPSCharacter* FPSCharacter = Cast<ACSBetauFPSCharacter>(GetPawn()))
	{
		FPSCharacter->ApplyViewmodelCustomization(ViewmodelLocation, ViewmodelRotation, ViewmodelScale);
	}

	if (ACSBetauGameMode* GameMode = GetWorld() ? Cast<ACSBetauGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
	{
		GameMode->SetPracticeBotCount(BotCount);
	}
}

void ACSBetauPlayerController::LoadSavedSettings()
{
	USaveGame* LoadedSave = UGameplayStatics::LoadGameFromSlot(SettingsSlotName, SettingsUserIndex);
	if (UCSBetauSettingsSave* SettingsSave = Cast<UCSBetauSettingsSave>(LoadedSave))
	{
		BotCount = FMath::Clamp(SettingsSave->BotCount, 0, MaxBotCount);
		SelectedMapIndex = FMath::Clamp(SettingsSave->SelectedMapIndex, 0, MapCount - 1);
		ViewmodelLocation.X = FMath::Clamp(SettingsSave->ViewmodelLocation.X, -40.0f, 70.0f);
		ViewmodelLocation.Y = FMath::Clamp(SettingsSave->ViewmodelLocation.Y, -35.0f, 45.0f);
		ViewmodelLocation.Z = FMath::Clamp(SettingsSave->ViewmodelLocation.Z, -70.0f, -5.0f);
		ViewmodelRotation.Pitch = FMath::Clamp(SettingsSave->ViewmodelRotation.Pitch, -20.0f, 20.0f);
		ViewmodelRotation.Yaw = FMath::Clamp(SettingsSave->ViewmodelRotation.Yaw, 70.0f, 115.0f);
		ViewmodelRotation.Roll = FMath::Clamp(SettingsSave->ViewmodelRotation.Roll, -25.0f, 25.0f);
		ViewmodelScale = FMath::Clamp(SettingsSave->ViewmodelScale, 0.35f, 0.95f);
	}
}

void ACSBetauPlayerController::SaveCurrentSettings() const
{
	UCSBetauSettingsSave* SettingsSave = Cast<UCSBetauSettingsSave>(
		UGameplayStatics::CreateSaveGameObject(UCSBetauSettingsSave::StaticClass()));
	if (!SettingsSave)
	{
		return;
	}

	SettingsSave->BotCount = BotCount;
	SettingsSave->SelectedMapIndex = SelectedMapIndex;
	SettingsSave->ViewmodelLocation = ViewmodelLocation;
	SettingsSave->ViewmodelRotation = ViewmodelRotation;
	SettingsSave->ViewmodelScale = ViewmodelScale;

	UGameplayStatics::SaveGameToSlot(SettingsSave, SettingsSlotName, SettingsUserIndex);
}

void ACSBetauPlayerController::StartGame()
{
	bGameStarted = true;
	SaveCurrentSettings();
	SetMenuMode(ECSBetauMenuMode::Playing);
	ApplySettingsToWorld();
}

void ACSBetauPlayerController::ToggleSettings()
{
	if (MenuMode == ECSBetauMenuMode::Settings)
	{
		SetMenuMode(bGameStarted ? ECSBetauMenuMode::Playing : ECSBetauMenuMode::MainMenu);
		return;
	}

	SetMenuMode(ECSBetauMenuMode::Settings);
}

void ACSBetauPlayerController::MenuAccept()
{
	if (MenuMode == ECSBetauMenuMode::MainMenu)
	{
		if (MainMenuSelection == 0)
		{
			StartGame();
		}
		else
		{
			SetMenuMode(ECSBetauMenuMode::Settings);
		}
	}
	else if (MenuMode == ECSBetauMenuMode::Settings && !bGameStarted)
	{
		StartGame();
	}
}

void ACSBetauPlayerController::MenuBack()
{
	if (MenuMode == ECSBetauMenuMode::Settings)
	{
		SetMenuMode(bGameStarted ? ECSBetauMenuMode::Playing : ECSBetauMenuMode::MainMenu);
	}
	else if (MenuMode == ECSBetauMenuMode::Playing)
	{
		MainMenuSelection = 0;
		SetMenuMode(ECSBetauMenuMode::MainMenu);
	}
	else if (MenuMode == ECSBetauMenuMode::MainMenu && bGameStarted)
	{
		SetMenuMode(ECSBetauMenuMode::Playing);
	}
}

void ACSBetauPlayerController::MenuUp()
{
	if (MenuMode == ECSBetauMenuMode::MainMenu)
	{
		MainMenuSelection = (MainMenuSelection + MainMenuItemCount - 1) % MainMenuItemCount;
	}
	else if (MenuMode == ECSBetauMenuMode::Settings)
	{
		SettingsSelection = (SettingsSelection + SettingsItemCount - 1) % SettingsItemCount;
	}
}

void ACSBetauPlayerController::MenuDown()
{
	if (MenuMode == ECSBetauMenuMode::MainMenu)
	{
		MainMenuSelection = (MainMenuSelection + 1) % MainMenuItemCount;
	}
	else if (MenuMode == ECSBetauMenuMode::Settings)
	{
		SettingsSelection = (SettingsSelection + 1) % SettingsItemCount;
	}
}

void ACSBetauPlayerController::MenuLeft()
{
	AdjustSelectedSetting(-1.0f);
}

void ACSBetauPlayerController::MenuRight()
{
	AdjustSelectedSetting(1.0f);
}

void ACSBetauPlayerController::ResetSelectedSetting()
{
	if (MenuMode != ECSBetauMenuMode::Settings)
	{
		return;
	}

	if (SettingsSelection == 0)
	{
		BotCount = 5;
	}
	else if (SettingsSelection >= 2)
	{
		ViewmodelLocation = FVector(18.0f, 12.0f, -44.0f);
		ViewmodelRotation = FRotator(0.0f, 96.0f, -3.0f);
		ViewmodelScale = 0.60f;
	}

	ApplySettingsToWorld();
	SaveCurrentSettings();
}

void ACSBetauPlayerController::AdjustSelectedSetting(float Direction)
{
	if (MenuMode != ECSBetauMenuMode::Settings)
	{
		return;
	}

	switch (SettingsSelection)
	{
	case 0:
		BotCount = FMath::Clamp(BotCount + (Direction > 0.0f ? 1 : -1), 0, MaxBotCount);
		break;
	case 1:
		SelectedMapIndex = 0;
		break;
	case 2:
		ViewmodelLocation.X = FMath::Clamp(ViewmodelLocation.X + Direction * ViewmodelMoveStep, -40.0f, 70.0f);
		break;
	case 3:
		ViewmodelLocation.Y = FMath::Clamp(ViewmodelLocation.Y + Direction * ViewmodelMoveStep, -35.0f, 45.0f);
		break;
	case 4:
		ViewmodelLocation.Z = FMath::Clamp(ViewmodelLocation.Z + Direction * ViewmodelMoveStep, -70.0f, -5.0f);
		break;
	case 5:
		ViewmodelScale = FMath::Clamp(ViewmodelScale + Direction * ViewmodelScaleStep, 0.35f, 0.95f);
		break;
	case 6:
		ViewmodelRotation.Pitch = FMath::Clamp(ViewmodelRotation.Pitch + Direction * ViewmodelRotationStep, -20.0f, 20.0f);
		break;
	case 7:
		ViewmodelRotation.Yaw = FMath::Clamp(ViewmodelRotation.Yaw + Direction * ViewmodelRotationStep, 70.0f, 115.0f);
		break;
	case 8:
		ViewmodelRotation.Roll = FMath::Clamp(ViewmodelRotation.Roll + Direction * ViewmodelRotationStep, -25.0f, 25.0f);
		break;
	default:
		break;
	}

	ApplySettingsToWorld();
	SaveCurrentSettings();
}
