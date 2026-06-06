#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CSBetauPracticeTarget.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class CSBETAUUE_API ACSBetauPracticeTarget : public AActor
{
	GENERATED_BODY()

public:
	ACSBetauPracticeTarget();

	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	UPROPERTY(EditDefaultsOnly, Category="Target")
	float MaxHealth = 100.0f;

	UPROPERTY(EditDefaultsOnly, Category="Target")
	float RespawnDelay = 2.6f;

	float Health = 100.0f;
	float HitFlashTimer = 0.0f;

	FTimerHandle RespawnTimerHandle;
	FTimerHandle FlashTimerHandle;

	UStaticMeshComponent* AddPart(FName Name, UStaticMesh* Mesh, const FVector& RelativeLocation, const FVector& RelativeScale);
	void SetTargetColor(const FLinearColor& Color);
	void DisableTarget();
	void RespawnTarget();
	void RestoreColor();
};
