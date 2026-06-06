#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CSBetauFPSCharacter.generated.h"

class UCameraComponent;
class UPointLightComponent;
class USceneComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;

UCLASS()
class CSBETAUUE_API ACSBetauFPSCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ACSBetauFPSCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	int32 GetCurrentAmmo() const { return CurrentAmmo; }
	int32 GetReserveAmmo() const { return ReserveAmmo; }
	int32 GetMagazineSize() const { return MagazineSize; }
	bool IsReloadingWeapon() const { return bReloading; }
	bool IsAimingWeapon() const { return AimAlpha > 0.5f; }
	float GetHitMarkerAlpha() const;
	float GetCrosshairSpread() const;
	void ApplyViewmodelCustomization(const FVector& NewLocation, const FRotator& NewRotation, float NewScale);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category="Camera")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	UPROPERTY(VisibleAnywhere, Category="Viewmodel")
	TObjectPtr<USceneComponent> ViewmodelRoot;

	UPROPERTY(VisibleAnywhere, Category="Viewmodel")
	TObjectPtr<USkeletalMeshComponent> ImportedRifleHands;

	UPROPERTY(VisibleAnywhere, Category="Viewmodel")
	TObjectPtr<UStaticMeshComponent> WeaponReceiver;

	UPROPERTY(VisibleAnywhere, Category="Viewmodel")
	TObjectPtr<UStaticMeshComponent> WeaponBarrel;

	UPROPERTY(VisibleAnywhere, Category="Viewmodel")
	TObjectPtr<UStaticMeshComponent> WeaponStock;

	UPROPERTY(VisibleAnywhere, Category="Viewmodel")
	TObjectPtr<UStaticMeshComponent> WeaponMagazine;

	UPROPERTY(VisibleAnywhere, Category="Viewmodel")
	TObjectPtr<UStaticMeshComponent> WeaponGrip;

	UPROPERTY(VisibleAnywhere, Category="Viewmodel")
	TObjectPtr<UStaticMeshComponent> WeaponSight;

	UPROPERTY(VisibleAnywhere, Category="Viewmodel")
	TObjectPtr<UStaticMeshComponent> WeaponMuzzleFlash;

	UPROPERTY(VisibleAnywhere, Category="Viewmodel")
	TObjectPtr<UStaticMeshComponent> RightSleeve;

	UPROPERTY(VisibleAnywhere, Category="Viewmodel")
	TObjectPtr<UStaticMeshComponent> RightHand;

	UPROPERTY(VisibleAnywhere, Category="Viewmodel")
	TObjectPtr<UStaticMeshComponent> LeftSleeve;

	UPROPERTY(VisibleAnywhere, Category="Viewmodel")
	TObjectPtr<UStaticMeshComponent> LeftHand;

	UPROPERTY(VisibleAnywhere, Category="Viewmodel")
	TObjectPtr<UPointLightComponent> MuzzleLight;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> ViewmodelParts;

	UPROPERTY(EditDefaultsOnly, Category="Movement")
	float WalkSpeed = 520.0f;

	UPROPERTY(EditDefaultsOnly, Category="Movement")
	float SprintSpeed = 760.0f;

	UPROPERTY(EditDefaultsOnly, Category="Weapon")
	float TraceDistance = 20000.0f;

	UPROPERTY(EditDefaultsOnly, Category="Weapon")
	int32 MagazineSize = 30;

	UPROPERTY(EditDefaultsOnly, Category="Weapon")
	int32 StartingReserveAmmo = 90;

	UPROPERTY(EditDefaultsOnly, Category="Weapon")
	float FireInterval = 0.095f;

	UPROPERTY(EditDefaultsOnly, Category="Weapon")
	float ReloadDuration = 1.55f;

	UPROPERTY(EditDefaultsOnly, Category="Weapon")
	float HipSpreadDegrees = 0.75f;

	UPROPERTY(EditDefaultsOnly, Category="Weapon")
	float AimSpreadDegrees = 0.16f;

	UPROPERTY(EditDefaultsOnly, Category="Weapon")
	float MovingSpreadDegrees = 0.45f;

	UPROPERTY(EditDefaultsOnly, Category="Viewmodel")
	FVector HipViewmodelLocation = FVector(40.0f, 25.0f, -42.0f);

	UPROPERTY(EditDefaultsOnly, Category="Viewmodel")
	FVector AimViewmodelLocation = FVector(35.0f, 2.0f, -28.0f);

	UPROPERTY(EditDefaultsOnly, Category="Viewmodel")
	FVector ImportedHipViewmodelLocation = FVector(18.0f, 12.0f, -44.0f);

	UPROPERTY(EditDefaultsOnly, Category="Viewmodel")
	FVector ImportedAimViewmodelLocation = FVector(18.0f, -3.0f, -28.0f);

	UPROPERTY(EditDefaultsOnly, Category="Viewmodel")
	FRotator ImportedHipViewmodelRotation = FRotator(0.0f, 96.0f, -3.0f);

	UPROPERTY(EditDefaultsOnly, Category="Viewmodel")
	FRotator ImportedAimViewmodelRotation = FRotator(0.0f, 91.0f, 0.0f);

	UPROPERTY(EditDefaultsOnly, Category="Viewmodel")
	float ImportedViewmodelScale = 0.60f;

	int32 CurrentAmmo = 30;
	int32 ReserveAmmo = 90;
	float FireCooldown = 0.0f;
	float FireAnimAge = 100.0f;
	float FireAnimDuration = 0.16f;
	float MuzzleFlashTime = 0.0f;
	float HitMarkerTime = 0.0f;
	float ReloadTimer = 0.0f;
	float AimAlpha = 0.0f;
	bool bWantsToFire = false;
	bool bReloading = false;
	bool bWantsToAim = false;
	bool bUsingImportedViewmodel = false;
	FVector MagazineBaseLocation = FVector::ZeroVector;

	void MoveForward(float Value);
	void MoveRight(float Value);
	void Turn(float Value);
	void LookUp(float Value);
	void StartSprint();
	void StopSprint();
	void StartFire();
	void StopFire();
	void TryFire();
	void StartAim();
	void StopAim();
	void StartReload();
	void FinishReload();
	void StartCrouch();
	void StopCrouch();
	bool IsGameplayInputAllowed() const;
	void UpdateWeaponState(float DeltaSeconds);
	void UpdateViewmodel(float DeltaSeconds);
	void ApplyViewmodelMaterials();
	void ConfigureImportedViewmodel();
	void SetPartColor(UStaticMeshComponent* Component, const FLinearColor& Color);
	UStaticMeshComponent* CreateViewmodelPart(FName Name, UStaticMesh* StaticMesh, const FVector& RelativeLocation, const FRotator& RelativeRotation, const FVector& RelativeScale);
};
