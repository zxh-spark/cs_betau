#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "CSBetauSettingsSave.generated.h"

UCLASS()
class CSBETAUUE_API UCSBetauSettingsSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 BotCount = 5;

	UPROPERTY()
	int32 SelectedMapIndex = 0;

	UPROPERTY()
	FVector ViewmodelLocation = FVector(18.0f, 12.0f, -44.0f);

	UPROPERTY()
	FRotator ViewmodelRotation = FRotator(0.0f, 96.0f, -3.0f);

	UPROPERTY()
	float ViewmodelScale = 0.60f;
};
