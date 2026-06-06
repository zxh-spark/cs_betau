#include "CSBetauFPSCharacter.h"

#include "CSBetauPlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Controller.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ACSBetauFPSCharacter::ACSBetauFPSCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 92.0f);

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 74.0f));
	FirstPersonCamera->bUsePawnControlRotation = true;
	FirstPersonCamera->FieldOfView = 96.0f;

	ViewmodelRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ViewmodelRoot"));
	ViewmodelRoot->SetupAttachment(FirstPersonCamera);
	ViewmodelRoot->SetRelativeLocation(HipViewmodelLocation);
	ViewmodelRoot->SetRelativeRotation(FRotator(-1.5f, 1.0f, 0.0f));

	ImportedRifleHands = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ImportedRifleHands"));
	ImportedRifleHands->SetupAttachment(ViewmodelRoot);
	ImportedRifleHands->SetRelativeLocation(ImportedHipViewmodelLocation);
	ImportedRifleHands->SetRelativeRotation(ImportedHipViewmodelRotation);
	ImportedRifleHands->SetRelativeScale3D(FVector(ImportedViewmodelScale));
	ImportedRifleHands->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ImportedRifleHands->SetOnlyOwnerSee(true);
	ImportedRifleHands->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> ImportedViewmodelAsset(TEXT("/Game/FPSRifleHands/rifle.rifle"));
	if (ImportedViewmodelAsset.Succeeded())
	{
		ImportedRifleHands->SetSkeletalMesh(ImportedViewmodelAsset.Object.Get());
		bUsingImportedViewmodel = true;
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cube = CubeMesh.Succeeded() ? CubeMesh.Object.Get() : nullptr;
	UStaticMesh* Sphere = SphereMesh.Succeeded() ? SphereMesh.Object.Get() : Cube;

	WeaponReceiver = CreateViewmodelPart(TEXT("WeaponReceiver"), Cube, FVector(18.0f, 0.0f, 0.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.58f, 0.105f, 0.16f));
	WeaponBarrel = CreateViewmodelPart(TEXT("WeaponBarrel"), Cube, FVector(56.0f, 0.0f, 1.8f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.54f, 0.045f, 0.055f));
	WeaponStock = CreateViewmodelPart(TEXT("WeaponStock"), Cube, FVector(-22.0f, 0.0f, -1.8f), FRotator(0.0f, 0.0f, -6.0f), FVector(0.42f, 0.13f, 0.13f));
	WeaponMagazine = CreateViewmodelPart(TEXT("WeaponMagazine"), Cube, FVector(12.0f, 0.5f, -17.0f), FRotator(-9.0f, 0.0f, 0.0f), FVector(0.16f, 0.09f, 0.30f));
	WeaponGrip = CreateViewmodelPart(TEXT("WeaponGrip"), Cube, FVector(-5.0f, 0.0f, -16.0f), FRotator(-18.0f, 0.0f, 0.0f), FVector(0.12f, 0.09f, 0.24f));
	WeaponSight = CreateViewmodelPart(TEXT("WeaponSight"), Cube, FVector(18.0f, 0.0f, 12.5f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.20f, 0.04f, 0.07f));
	WeaponMuzzleFlash = CreateViewmodelPart(TEXT("WeaponMuzzleFlash"), Sphere, FVector(88.0f, 0.0f, 2.2f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f));
	RightSleeve = CreateViewmodelPart(TEXT("RightSleeve"), Cube, FVector(-18.0f, 14.0f, -27.0f), FRotator(-15.0f, 5.0f, 12.0f), FVector(0.34f, 0.09f, 0.105f));
	RightHand = CreateViewmodelPart(TEXT("RightHand"), Sphere, FVector(2.0f, 10.0f, -20.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.105f, 0.070f, 0.055f));
	LeftSleeve = CreateViewmodelPart(TEXT("LeftSleeve"), Cube, FVector(34.0f, -13.0f, -24.0f), FRotator(-6.0f, -10.0f, -8.0f), FVector(0.34f, 0.085f, 0.105f));
	LeftHand = CreateViewmodelPart(TEXT("LeftHand"), Sphere, FVector(47.0f, -7.5f, -13.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.105f, 0.068f, 0.055f));
	if (WeaponMuzzleFlash)
	{
		WeaponMuzzleFlash->SetVisibility(false);
	}

	MuzzleLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleLight"));
	MuzzleLight->SetupAttachment(ViewmodelRoot);
	MuzzleLight->SetRelativeLocation(FVector(88.0f, 0.0f, 2.2f));
	MuzzleLight->SetIntensity(0.0f);
	MuzzleLight->SetAttenuationRadius(850.0f);
	MuzzleLight->SetLightColor(FLinearColor(1.0f, 0.62f, 0.22f));
	MuzzleLight->SetCastShadows(false);

	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->BrakingDecelerationWalking = 1800.0f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;

	CurrentAmmo = MagazineSize;
	ReserveAmmo = StartingReserveAmmo;
	MagazineBaseLocation = WeaponMagazine ? WeaponMagazine->GetRelativeLocation() : FVector::ZeroVector;
}

void ACSBetauFPSCharacter::BeginPlay()
{
	Super::BeginPlay();
	ApplyViewmodelMaterials();
	ConfigureImportedViewmodel();
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		PlayerController->SetShowMouseCursor(false);
		PlayerController->SetInputMode(FInputModeGameOnly());
	}
}

void ACSBetauFPSCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateWeaponState(DeltaSeconds);
	UpdateViewmodel(DeltaSeconds);
}

void ACSBetauFPSCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &ACSBetauFPSCharacter::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &ACSBetauFPSCharacter::MoveRight);
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &ACSBetauFPSCharacter::Turn);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &ACSBetauFPSCharacter::LookUp);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &ACSBetauFPSCharacter::StartSprint);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &ACSBetauFPSCharacter::StopSprint);
	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Pressed, this, &ACSBetauFPSCharacter::StartFire);
	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Released, this, &ACSBetauFPSCharacter::StopFire);
	PlayerInputComponent->BindAction(TEXT("Aim"), IE_Pressed, this, &ACSBetauFPSCharacter::StartAim);
	PlayerInputComponent->BindAction(TEXT("Aim"), IE_Released, this, &ACSBetauFPSCharacter::StopAim);
	PlayerInputComponent->BindAction(TEXT("Reload"), IE_Pressed, this, &ACSBetauFPSCharacter::StartReload);
	PlayerInputComponent->BindAction(TEXT("Crouch"), IE_Pressed, this, &ACSBetauFPSCharacter::StartCrouch);
	PlayerInputComponent->BindAction(TEXT("Crouch"), IE_Released, this, &ACSBetauFPSCharacter::StopCrouch);
}

void ACSBetauFPSCharacter::MoveForward(float Value)
{
	if (Value != 0.0f && IsGameplayInputAllowed())
	{
		AddMovementInput(GetActorForwardVector(), Value);
	}
}

void ACSBetauFPSCharacter::MoveRight(float Value)
{
	if (Value != 0.0f && IsGameplayInputAllowed())
	{
		AddMovementInput(GetActorRightVector(), Value);
	}
}

void ACSBetauFPSCharacter::Turn(float Value)
{
	if (IsGameplayInputAllowed())
	{
		AddControllerYawInput(Value);
	}
}

void ACSBetauFPSCharacter::LookUp(float Value)
{
	if (IsGameplayInputAllowed())
	{
		AddControllerPitchInput(Value);
	}
}

void ACSBetauFPSCharacter::StartSprint()
{
	if (!IsGameplayInputAllowed() || bWantsToAim)
	{
		return;
	}
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void ACSBetauFPSCharacter::StopSprint()
{
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void ACSBetauFPSCharacter::StartFire()
{
	if (!IsGameplayInputAllowed())
	{
		return;
	}
	bWantsToFire = true;
	TryFire();
}

void ACSBetauFPSCharacter::StopFire()
{
	bWantsToFire = false;
}

void ACSBetauFPSCharacter::TryFire()
{
	if (!IsGameplayInputAllowed() || !FirstPersonCamera || FireCooldown > 0.0f || bReloading)
	{
		return;
	}

	if (CurrentAmmo <= 0)
	{
		StartReload();
		return;
	}

	--CurrentAmmo;
	FireCooldown = FireInterval;
	FireAnimAge = 0.0f;
	MuzzleFlashTime = 0.055f;
	if (WeaponMuzzleFlash)
	{
		WeaponMuzzleFlash->SetVisibility(true);
	}
	if (MuzzleLight)
	{
		MuzzleLight->SetIntensity(5200.0f);
	}

	const FVector Start = FirstPersonCamera->GetComponentLocation();
	const float Speed = GetVelocity().Size2D();
	const float SpreadDegrees = FMath::Max(bWantsToAim ? AimSpreadDegrees : HipSpreadDegrees, Speed > 20.0f ? MovingSpreadDegrees : 0.0f);
	const FVector ShotDirection = FMath::VRandCone(FirstPersonCamera->GetForwardVector(), FMath::DegreesToRadians(SpreadDegrees));
	const FVector End = Start + ShotDirection * TraceDistance;

	FHitResult Hit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CSBetauWeaponTrace), true, this);
	GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, QueryParams);

	const FVector Impact = Hit.bBlockingHit ? Hit.ImpactPoint : End;
	DrawDebugLine(GetWorld(), Start, Impact, FColor(255, 190, 96), false, 0.045f, 0, 1.2f);
	if (Hit.bBlockingHit)
	{
		DrawDebugSphere(GetWorld(), Hit.ImpactPoint, 9.0f, 10, FColor(255, 80, 48), false, 0.14f);
		UGameplayStatics::ApplyPointDamage(Hit.GetActor(), 34.0f, ShotDirection, Hit, GetController(), this, nullptr);
		HitMarkerTime = 0.18f;
	}

	if (AController* OwningController = GetController())
	{
		const float PitchKick = bWantsToAim ? -0.34f : -0.72f;
		const float YawKick = FMath::RandRange(-0.16f, 0.16f);
		OwningController->SetControlRotation(OwningController->GetControlRotation() + FRotator(PitchKick, YawKick, 0.0f));
	}
}

void ACSBetauFPSCharacter::StartAim()
{
	if (!IsGameplayInputAllowed())
	{
		return;
	}
	bWantsToAim = true;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed * 0.72f;
}

void ACSBetauFPSCharacter::StopAim()
{
	bWantsToAim = false;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void ACSBetauFPSCharacter::StartReload()
{
	if (!IsGameplayInputAllowed() || bReloading || CurrentAmmo >= MagazineSize || ReserveAmmo <= 0)
	{
		return;
	}

	bReloading = true;
	bWantsToFire = false;
	ReloadTimer = ReloadDuration;
}

void ACSBetauFPSCharacter::FinishReload()
{
	const int32 Needed = MagazineSize - CurrentAmmo;
	const int32 Loaded = FMath::Min(Needed, ReserveAmmo);
	CurrentAmmo += Loaded;
	ReserveAmmo -= Loaded;
	bReloading = false;
	ReloadTimer = 0.0f;
}

void ACSBetauFPSCharacter::StartCrouch()
{
	if (!IsGameplayInputAllowed())
	{
		return;
	}
	Crouch();
}

void ACSBetauFPSCharacter::StopCrouch()
{
	UnCrouch();
}

bool ACSBetauFPSCharacter::IsGameplayInputAllowed() const
{
	const ACSBetauPlayerController* CSController = Cast<ACSBetauPlayerController>(GetController());
	return !CSController || CSController->GetMenuMode() == ECSBetauMenuMode::Playing;
}

void ACSBetauFPSCharacter::UpdateWeaponState(float DeltaSeconds)
{
	FireCooldown = FMath::Max(0.0f, FireCooldown - DeltaSeconds);
	FireAnimAge += DeltaSeconds;
	MuzzleFlashTime = FMath::Max(0.0f, MuzzleFlashTime - DeltaSeconds);
	HitMarkerTime = FMath::Max(0.0f, HitMarkerTime - DeltaSeconds);

	if (MuzzleFlashTime <= 0.0f)
	{
		if (WeaponMuzzleFlash)
		{
			WeaponMuzzleFlash->SetVisibility(false);
		}
		if (MuzzleLight)
		{
			MuzzleLight->SetIntensity(0.0f);
		}
	}

	if (bReloading)
	{
		ReloadTimer -= DeltaSeconds;
		if (ReloadTimer <= 0.0f)
		{
			FinishReload();
		}
	}
	else if (bWantsToFire)
	{
		TryFire();
	}
}

void ACSBetauFPSCharacter::UpdateViewmodel(float DeltaSeconds)
{
	if (!ViewmodelRoot)
	{
		return;
	}

	const float TargetAim = bWantsToAim && !bReloading ? 1.0f : 0.0f;
	AimAlpha = FMath::FInterpTo(AimAlpha, TargetAim, DeltaSeconds, 12.0f);

	const float Speed = GetVelocity().Size2D();
	const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	const float BobScale = FMath::Clamp(Speed / WalkSpeed, 0.0f, 1.4f) * (1.0f - AimAlpha * 0.75f);
	const float BobZ = FMath::Sin(Time * 10.5f) * 0.75f * BobScale;
	const float BobY = FMath::Sin(Time * 5.25f) * 0.55f * BobScale;

	const float FireT = FMath::Clamp(FireAnimAge / FireAnimDuration, 0.0f, 1.0f);
	const float Recoil = FMath::Sin((1.0f - FireT) * PI) * (1.0f - FireT);
	FVector TargetLocation = FMath::Lerp(HipViewmodelLocation, AimViewmodelLocation, AimAlpha);
	TargetLocation += FVector(-7.0f * Recoil, BobY, BobZ + 4.0f * Recoil);
	FRotator TargetRotation(-1.5f - Recoil * 3.2f, 1.0f + Recoil * 0.8f, Recoil * 4.0f);
	const FVector ImportedBaseLocation = FMath::Lerp(ImportedHipViewmodelLocation, ImportedAimViewmodelLocation, AimAlpha);
	const FRotator ImportedBaseRotation(
		FMath::Lerp(ImportedHipViewmodelRotation.Pitch, ImportedAimViewmodelRotation.Pitch, AimAlpha),
		FMath::Lerp(ImportedHipViewmodelRotation.Yaw, ImportedAimViewmodelRotation.Yaw, AimAlpha),
		FMath::Lerp(ImportedHipViewmodelRotation.Roll, ImportedAimViewmodelRotation.Roll, AimAlpha));

	if (bReloading)
	{
		const float ReloadProgress = 1.0f - FMath::Clamp(ReloadTimer / ReloadDuration, 0.0f, 1.0f);
		const float DownUp = FMath::Sin(ReloadProgress * PI);
		TargetLocation += FVector(-4.0f, 1.5f, -12.0f * DownUp);
		TargetRotation += FRotator(-8.0f * DownUp, 6.0f * DownUp, -10.0f * DownUp);
		if (WeaponMagazine)
		{
			const float MagDrop = FMath::Sin(FMath::Clamp(ReloadProgress * 1.8f, 0.0f, 1.0f) * PI);
			WeaponMagazine->SetRelativeLocation(MagazineBaseLocation + FVector(0.0f, 0.0f, -18.0f * MagDrop));
		}
		if (ImportedRifleHands && bUsingImportedViewmodel)
		{
			ImportedRifleHands->SetRelativeLocation(ImportedBaseLocation + FVector(-3.0f, 0.0f, -10.0f * DownUp));
			ImportedRifleHands->SetRelativeRotation(ImportedBaseRotation + FRotator(-6.0f * DownUp, 5.0f * DownUp, -8.0f * DownUp));
		}
	}
	else if (WeaponMagazine)
	{
		WeaponMagazine->SetRelativeLocation(FMath::VInterpTo(WeaponMagazine->GetRelativeLocation(), MagazineBaseLocation, DeltaSeconds, 16.0f));
		if (ImportedRifleHands && bUsingImportedViewmodel)
		{
			ImportedRifleHands->SetRelativeLocation(FMath::VInterpTo(ImportedRifleHands->GetRelativeLocation(), ImportedBaseLocation, DeltaSeconds, 16.0f));
			ImportedRifleHands->SetRelativeRotation(FMath::RInterpTo(ImportedRifleHands->GetRelativeRotation(), ImportedBaseRotation, DeltaSeconds, 16.0f));
		}
	}

	ViewmodelRoot->SetRelativeLocation(FMath::VInterpTo(ViewmodelRoot->GetRelativeLocation(), TargetLocation, DeltaSeconds, 22.0f));
	ViewmodelRoot->SetRelativeRotation(FMath::RInterpTo(ViewmodelRoot->GetRelativeRotation(), TargetRotation, DeltaSeconds, 20.0f));
	FirstPersonCamera->FieldOfView = FMath::FInterpTo(FirstPersonCamera->FieldOfView, bWantsToAim ? 80.0f : 96.0f, DeltaSeconds, 10.0f);
}

float ACSBetauFPSCharacter::GetHitMarkerAlpha() const
{
	return FMath::Clamp(HitMarkerTime / 0.18f, 0.0f, 1.0f);
}

float ACSBetauFPSCharacter::GetCrosshairSpread() const
{
	const float SpeedFactor = FMath::Clamp(GetVelocity().Size2D() / WalkSpeed, 0.0f, 1.0f);
	const float FireFactor = FMath::Clamp(1.0f - FireAnimAge / FireAnimDuration, 0.0f, 1.0f);
	const float AimFactor = 1.0f - AimAlpha * 0.55f;
	return (8.0f + SpeedFactor * 14.0f + FireFactor * 18.0f) * AimFactor;
}

void ACSBetauFPSCharacter::ApplyViewmodelCustomization(const FVector& NewLocation, const FRotator& NewRotation, float NewScale)
{
	ImportedHipViewmodelLocation = NewLocation;
	ImportedHipViewmodelRotation = NewRotation;
	ImportedViewmodelScale = FMath::Clamp(NewScale, 0.35f, 0.95f);

	HipViewmodelLocation.Z = FMath::Clamp(NewLocation.Z - 4.0f, -72.0f, -12.0f);
	HipViewmodelLocation.Y = FMath::Clamp(25.0f + NewLocation.Y * 0.15f, 10.0f, 35.0f);
	AimViewmodelLocation.Z = FMath::Clamp(NewLocation.Z + 16.0f, -42.0f, -12.0f);

	if (ImportedRifleHands)
	{
		ImportedRifleHands->SetRelativeLocation(ImportedHipViewmodelLocation);
		ImportedRifleHands->SetRelativeRotation(ImportedHipViewmodelRotation);
		ImportedRifleHands->SetRelativeScale3D(FVector(ImportedViewmodelScale));
	}
}

UStaticMeshComponent* ACSBetauFPSCharacter::CreateViewmodelPart(FName Name, UStaticMesh* StaticMesh, const FVector& RelativeLocation, const FRotator& RelativeRotation, const FVector& RelativeScale)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(ViewmodelRoot);
	Part->SetStaticMesh(StaticMesh);
	Part->SetRelativeLocation(RelativeLocation);
	Part->SetRelativeRotation(RelativeRotation);
	Part->SetRelativeScale3D(RelativeScale);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetOnlyOwnerSee(true);
	Part->SetCastShadow(false);
	ViewmodelParts.Add(Part);
	return Part;
}

void ACSBetauFPSCharacter::ApplyViewmodelMaterials()
{
	SetPartColor(WeaponReceiver, FLinearColor(0.045f, 0.048f, 0.052f, 1.0f));
	SetPartColor(WeaponBarrel, FLinearColor(0.018f, 0.019f, 0.020f, 1.0f));
	SetPartColor(WeaponStock, FLinearColor(0.030f, 0.032f, 0.034f, 1.0f));
	SetPartColor(WeaponMagazine, FLinearColor(0.025f, 0.026f, 0.028f, 1.0f));
	SetPartColor(WeaponGrip, FLinearColor(0.022f, 0.023f, 0.024f, 1.0f));
	SetPartColor(WeaponSight, FLinearColor(0.010f, 0.011f, 0.012f, 1.0f));
	SetPartColor(RightSleeve, FLinearColor(0.035f, 0.055f, 0.070f, 1.0f));
	SetPartColor(LeftSleeve, FLinearColor(0.035f, 0.055f, 0.070f, 1.0f));
	SetPartColor(RightHand, FLinearColor(0.76f, 0.50f, 0.34f, 1.0f));
	SetPartColor(LeftHand, FLinearColor(0.76f, 0.50f, 0.34f, 1.0f));
	SetPartColor(WeaponMuzzleFlash, FLinearColor(1.0f, 0.54f, 0.12f, 1.0f));
}

void ACSBetauFPSCharacter::ConfigureImportedViewmodel()
{
	bUsingImportedViewmodel = ImportedRifleHands && ImportedRifleHands->GetSkeletalMeshAsset();
	if (ImportedRifleHands)
	{
		ImportedRifleHands->SetVisibility(bUsingImportedViewmodel);
	}

	for (UStaticMeshComponent* Part : ViewmodelParts)
	{
		if (Part)
		{
			Part->SetVisibility(!bUsingImportedViewmodel);
		}
	}

	if (WeaponMuzzleFlash)
	{
		WeaponMuzzleFlash->SetVisibility(false);
	}
}

void ACSBetauFPSCharacter::SetPartColor(UStaticMeshComponent* Component, const FLinearColor& Color)
{
	if (!Component)
	{
		return;
	}

	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Component->GetMaterial(0), this);
	if (Material)
	{
		Material->SetVectorParameterValue(TEXT("Color"), Color);
		Material->SetVectorParameterValue(TEXT("BaseColor"), Color);
		Component->SetMaterial(0, Material);
	}
}
