#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CSBetauGameMode.generated.h"

UCLASS()
class CSBETAUUE_API ACSBetauGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACSBetauGameMode();

	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;

	void SetPracticeBotCount(int32 NewCount);
	int32 GetPracticeBotCount() const { return PracticeBotCount; }

private:
	UPROPERTY()
	TArray<TObjectPtr<AActor>> SpawnedTargets;

	int32 PracticeBotCount = 5;

	void SpawnPracticeTargets();
	void ClearPracticeTargets();
};
