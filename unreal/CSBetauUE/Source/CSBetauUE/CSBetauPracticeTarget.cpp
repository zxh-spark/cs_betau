#include "CSBetauPracticeTarget.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ACSBetauPracticeTarget::ACSBetauPracticeTarget()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cube = CubeMesh.Succeeded() ? CubeMesh.Object.Get() : nullptr;
	UStaticMesh* Sphere = SphereMesh.Succeeded() ? SphereMesh.Object.Get() : Cube;

	AddPart(TEXT("Body"), Cube, FVector(0.0f, 0.0f, 98.0f), FVector(0.72f, 0.36f, 1.08f));
	AddPart(TEXT("Head"), Sphere, FVector(0.0f, 0.0f, 190.0f), FVector(0.34f, 0.34f, 0.34f));
	AddPart(TEXT("LeftArm"), Cube, FVector(0.0f, -35.0f, 116.0f), FVector(0.22f, 0.18f, 0.72f));
	AddPart(TEXT("RightArm"), Cube, FVector(0.0f, 35.0f, 116.0f), FVector(0.22f, 0.18f, 0.72f));
	AddPart(TEXT("LeftLeg"), Cube, FVector(0.0f, -16.0f, 32.0f), FVector(0.24f, 0.20f, 0.64f));
	AddPart(TEXT("RightLeg"), Cube, FVector(0.0f, 16.0f, 32.0f), FVector(0.24f, 0.20f, 0.64f));

	Health = MaxHealth;
}

void ACSBetauPracticeTarget::BeginPlay()
{
	Super::BeginPlay();
	SetTargetColor(FLinearColor(0.18f, 0.22f, 0.25f, 1.0f));
}

float ACSBetauPracticeTarget::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	Health -= DamageAmount;

	SetTargetColor(FLinearColor(0.95f, 0.18f, 0.10f, 1.0f));
	GetWorldTimerManager().ClearTimer(FlashTimerHandle);
	GetWorldTimerManager().SetTimer(FlashTimerHandle, this, &ACSBetauPracticeTarget::RestoreColor, 0.09f, false);

	DrawDebugString(GetWorld(), GetActorLocation() + FVector(0.0f, 0.0f, 230.0f), FString::Printf(TEXT("-%.0f"), DamageAmount), nullptr, FColor::Orange, 0.28f, true);

	if (Health <= 0.0f)
	{
		DisableTarget();
	}

	return Applied > 0.0f ? Applied : DamageAmount;
}

UStaticMeshComponent* ACSBetauPracticeTarget::AddPart(FName Name, UStaticMesh* Mesh, const FVector& RelativeLocation, const FVector& RelativeScale)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(SceneRoot);
	Part->SetStaticMesh(Mesh);
	Part->SetRelativeLocation(RelativeLocation);
	Part->SetRelativeScale3D(RelativeScale);
	Part->SetCollisionProfileName(TEXT("BlockAll"));
	Part->SetGenerateOverlapEvents(false);
	Parts.Add(Part);
	return Part;
}

void ACSBetauPracticeTarget::SetTargetColor(const FLinearColor& Color)
{
	for (UStaticMeshComponent* Part : Parts)
	{
		if (!Part)
		{
			continue;
		}

		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Part->GetMaterial(0), this);
		if (Material)
		{
			Material->SetVectorParameterValue(TEXT("Color"), Color);
			Material->SetVectorParameterValue(TEXT("BaseColor"), Color);
			Part->SetMaterial(0, Material);
		}
	}
}

void ACSBetauPracticeTarget::DisableTarget()
{
	SetActorHiddenInGame(true);
	for (UStaticMeshComponent* Part : Parts)
	{
		if (Part)
		{
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}

	GetWorldTimerManager().SetTimer(RespawnTimerHandle, this, &ACSBetauPracticeTarget::RespawnTarget, RespawnDelay, false);
}

void ACSBetauPracticeTarget::RespawnTarget()
{
	Health = MaxHealth;
	SetActorHiddenInGame(false);
	for (UStaticMeshComponent* Part : Parts)
	{
		if (Part)
		{
			Part->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		}
	}
	SetTargetColor(FLinearColor(0.18f, 0.22f, 0.25f, 1.0f));
}

void ACSBetauPracticeTarget::RestoreColor()
{
	if (!IsHidden())
	{
		SetTargetColor(FLinearColor(0.18f, 0.22f, 0.25f, 1.0f));
	}
}
