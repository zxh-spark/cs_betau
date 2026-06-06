#include "CSBetauGameMode.h"

#include "CSBetauDust2Blockout.h"
#include "CSBetauFPSCharacter.h"
#include "CSBetauHUD.h"
#include "CSBetauPracticeTarget.h"
#include "CSBetauPlayerController.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

ACSBetauGameMode::ACSBetauGameMode()
{
	DefaultPawnClass = ACSBetauFPSCharacter::StaticClass();
	HUDClass = ACSBetauHUD::StaticClass();
	PlayerControllerClass = ACSBetauPlayerController::StaticClass();
}

void ACSBetauGameMode::StartPlay()
{
	Super::StartPlay();

	UWorld* World = GetWorld();
	if (World)
	{
		World->SpawnActor<ACSBetauDust2Blockout>(FVector::ZeroVector, FRotator::ZeroRotator);
		SpawnPracticeTargets();
	}
}

void ACSBetauGameMode::RestartPlayer(AController* NewPlayer)
{
	if (!NewPlayer || NewPlayer->GetPawn())
	{
		return;
	}

	const FTransform SpawnTransform(FRotator(0.0f, -90.0f, 0.0f), FVector(6300.0f, 11400.0f, 180.0f));
	APawn* NewPawn = SpawnDefaultPawnAtTransform(NewPlayer, SpawnTransform);
	if (NewPawn)
	{
		NewPlayer->Possess(NewPawn);
	}
}

void ACSBetauGameMode::SetPracticeBotCount(int32 NewCount)
{
	const int32 ClampedCount = FMath::Clamp(NewCount, 0, 12);
	if (PracticeBotCount == ClampedCount && SpawnedTargets.Num() == PracticeBotCount)
	{
		return;
	}

	PracticeBotCount = ClampedCount;
	SpawnPracticeTargets();
}

void ACSBetauGameMode::SpawnPracticeTargets()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	ClearPracticeTargets();

	static const FVector Locations[] = {
		FVector(6200.0f, 9800.0f, 18.0f),
		FVector(5400.0f, 9400.0f, 18.0f),
		FVector(7000.0f, 9400.0f, 18.0f),
		FVector(6200.0f, 7200.0f, 18.0f),
		FVector(10800.0f, 2500.0f, 18.0f),
		FVector(2700.0f, 8700.0f, 18.0f),
		FVector(1900.0f, 6200.0f, 18.0f),
		FVector(6100.0f, 5700.0f, 18.0f),
		FVector(4500.0f, 3700.0f, 18.0f),
		FVector(9800.0f, 6500.0f, 18.0f),
		FVector(11200.0f, 3200.0f, 18.0f),
		FVector(4700.0f, 1700.0f, 18.0f)
	};

	static const FRotator Rotations[] = {
		FRotator(0.0f, 180.0f, 0.0f),
		FRotator(0.0f, 165.0f, 0.0f),
		FRotator(0.0f, -165.0f, 0.0f),
		FRotator(0.0f, 180.0f, 0.0f),
		FRotator(0.0f, 90.0f, 0.0f),
		FRotator(0.0f, 110.0f, 0.0f),
		FRotator(0.0f, 85.0f, 0.0f),
		FRotator(0.0f, 180.0f, 0.0f),
		FRotator(0.0f, -90.0f, 0.0f),
		FRotator(0.0f, -130.0f, 0.0f),
		FRotator(0.0f, 90.0f, 0.0f),
		FRotator(0.0f, 0.0f, 0.0f)
	};

	const int32 Count = FMath::Min(PracticeBotCount, static_cast<int32>(UE_ARRAY_COUNT(Locations)));
	for (int32 Index = 0; Index < Count; ++Index)
	{
		if (AActor* Target = World->SpawnActor<ACSBetauPracticeTarget>(Locations[Index], Rotations[Index]))
		{
			SpawnedTargets.Add(Target);
		}
	}
}

void ACSBetauGameMode::ClearPracticeTargets()
{
	for (AActor* Target : SpawnedTargets)
	{
		if (Target)
		{
			Target->Destroy();
		}
	}
	SpawnedTargets.Empty();
}
