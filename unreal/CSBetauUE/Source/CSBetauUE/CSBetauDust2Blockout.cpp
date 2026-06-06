#include "CSBetauDust2Blockout.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	FLinearColor SandA(0.68f, 0.58f, 0.42f, 1.0f);
	FLinearColor SandB(0.55f, 0.48f, 0.36f, 1.0f);
	FLinearColor Concrete(0.58f, 0.54f, 0.47f, 1.0f);
	FLinearColor Metal(0.32f, 0.36f, 0.39f, 1.0f);
	FLinearColor Crate(0.45f, 0.28f, 0.14f, 1.0f);
	FLinearColor ARed(0.70f, 0.18f, 0.14f, 1.0f);
	FLinearColor BBlue(0.16f, 0.32f, 0.72f, 1.0f);
}

ACSBetauDust2Blockout::ACSBetauDust2Blockout()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeAsset.Succeeded())
	{
		CubeMesh = CubeAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderAsset.Succeeded())
	{
		CylinderMesh = CylinderAsset.Object;
	}

	SunLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("SunLight"));
	SunLight->SetupAttachment(SceneRoot);
	SunLight->SetWorldRotation(FRotator(-42.0f, -28.0f, 0.0f));
	SunLight->SetIntensity(6.5f);
	SunLight->SetLightColor(FLinearColor(1.0f, 0.91f, 0.78f));
	SunLight->CastShadows = true;

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(SceneRoot);
	SkyLight->Intensity = 0.8f;

	HeightFog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("HeightFog"));
	HeightFog->SetupAttachment(SceneRoot);
	HeightFog->SetFogDensity(0.007f);
	HeightFog->SetFogHeightFalloff(0.35f);
	HeightFog->SetFogInscatteringColor(FLinearColor(0.72f, 0.68f, 0.58f));
}

void ACSBetauDust2Blockout::BeginPlay()
{
	Super::BeginPlay();
	GenerateMap();
}

void ACSBetauDust2Blockout::GenerateMap()
{
	ClearGeneratedMeshes();

	bool Walkable[GridSize][GridSize] = {};

	CarveRect(Walkable, 22, 52, 41, 62);
	CarveRect(Walkable, 12, 46, 30, 57);
	CarveRect(Walkable, 29, 36, 41, 54);
	CarveRect(Walkable, 42, 45, 59, 59);

	CarveRect(Walkable, 6, 38, 18, 48);
	CarveRect(Walkable, 5, 16, 14, 42);
	CarveRect(Walkable, 3, 8, 17, 18);
	CarveRect(Walkable, 13, 8, 29, 17);

	CarveRect(Walkable, 15, 3, 32, 12);
	CarveRect(Walkable, 24, 2, 32, 8);
	CarveRect(Walkable, 20, 12, 33, 20);
	CarveRect(Walkable, 23, 18, 37, 27);
	CarveRect(Walkable, 28, 8, 37, 18);

	CarveRect(Walkable, 27, 24, 45, 37);
	CarveRect(Walkable, 37, 16, 48, 27);
	CarveRect(Walkable, 31, 6, 46, 16);
	CarveRect(Walkable, 40, 10, 51, 18);

	CarveRect(Walkable, 40, 35, 53, 48);
	CarveRect(Walkable, 48, 24, 60, 38);
	CarveRect(Walkable, 47, 18, 57, 27);
	CarveRect(Walkable, 47, 8, 62, 21);

	AddBox(TEXT("Dust2_Floor"), 32.0f, 32.0f, 64.0f, 64.0f, 12.0f, SandA);
	AddFloorPlate(TEXT("TSpawn"), 31.5f, 57.0f, 19.0f, 10.0f, FLinearColor(0.50f, 0.36f, 0.20f, 1.0f));
	AddFloorPlate(TEXT("LongA"), 9.5f, 29.0f, 9.0f, 26.0f, SandB);
	AddFloorPlate(TEXT("TopMid"), 36.0f, 30.5f, 18.0f, 13.0f, SandB);
	AddFloorPlate(TEXT("Catwalk"), 30.0f, 21.5f, 14.0f, 9.0f, FLinearColor(0.52f, 0.47f, 0.34f, 1.0f));
	AddFloorPlate(TEXT("Tunnels"), 52.0f, 31.0f, 16.0f, 14.0f, SandB);
	AddFloorPlate(TEXT("ASiteMark"), 23.0f, 7.0f, 12.0f, 7.0f, ARed);
	AddFloorPlate(TEXT("BSiteMark"), 55.0f, 15.0f, 11.0f, 8.0f, BBlue);

	EmitGridWalls(Walkable);
	AddDust2Landmarks();
	AddTrainingRangeProps();
}

void ACSBetauDust2Blockout::ClearGeneratedMeshes()
{
	for (UStaticMeshComponent* Component : GeneratedMeshes)
	{
		if (Component)
		{
			Component->DestroyComponent();
		}
	}
	GeneratedMeshes.Empty();
	for (UTextRenderComponent* Component : GeneratedLabels)
	{
		if (Component)
		{
			Component->DestroyComponent();
		}
	}
	GeneratedLabels.Empty();
}

void ACSBetauDust2Blockout::CarveRect(bool Walkable[GridSize][GridSize], int32 MinX, int32 MinY, int32 MaxX, int32 MaxY) const
{
	MinX = FMath::Clamp(MinX, 1, GridSize - 1);
	MinY = FMath::Clamp(MinY, 1, GridSize - 1);
	MaxX = FMath::Clamp(MaxX, 1, GridSize - 1);
	MaxY = FMath::Clamp(MaxY, 1, GridSize - 1);

	for (int32 Y = MinY; Y < MaxY; ++Y)
	{
		for (int32 X = MinX; X < MaxX; ++X)
		{
			Walkable[Y][X] = true;
		}
	}
}

void ACSBetauDust2Blockout::EmitGridWalls(bool Walkable[GridSize][GridSize])
{
	for (int32 Y = 0; Y < GridSize; ++Y)
	{
		int32 X = 0;
		while (X < GridSize)
		{
			if (Walkable[Y][X])
			{
				++X;
				continue;
			}

			const int32 Start = X;
			while (X < GridSize && !Walkable[Y][X])
			{
				++X;
			}

			const int32 Width = X - Start;
			const FLinearColor WallColor = (Y < 20 || X > 46) ? Concrete : SandB;
			AddBox(TEXT("Dust2_Wall"), static_cast<float>(Start) + Width * 0.5f, static_cast<float>(Y) + 0.5f, static_cast<float>(Width), 1.0f, WallHeight, WallColor);
		}
	}
}

void ACSBetauDust2Blockout::AddDust2Landmarks()
{
	AddBox(TEXT("LongDoorLeft"), 7.2f, 41.4f, 0.7f, 4.6f, 360.0f, Metal);
	AddBox(TEXT("LongDoorRight"), 14.2f, 41.4f, 0.7f, 4.6f, 360.0f, Metal);
	AddBox(TEXT("PitBoxesA"), 8.0f, 13.2f, 2.2f, 2.4f, 120.0f, Crate);
	AddBox(TEXT("PitBoxesB"), 12.5f, 14.2f, 2.0f, 1.8f, 100.0f, Crate);

	AddBox(TEXT("ASiteBoxA"), 18.5f, 7.2f, 3.6f, 2.6f, 140.0f, Crate);
	AddBox(TEXT("ASiteBoxB"), 23.2f, 5.8f, 2.4f, 2.4f, 180.0f, Crate);
	AddBox(TEXT("GooseWall"), 27.8f, 4.8f, 1.4f, 3.8f, 220.0f, Concrete);
	AddBox(TEXT("ShortBarrels"), 21.4f, 17.2f, 1.2f, 2.0f, 110.0f, Metal);

	AddBox(TEXT("Xbox"), 31.0f, 28.4f, 3.4f, 2.2f, 125.0f, Crate);
	AddBox(TEXT("MidDoorLeft"), 39.5f, 21.6f, 3.0f, 0.7f, 360.0f, Metal);
	AddBox(TEXT("MidDoorRight"), 45.0f, 21.6f, 3.0f, 0.7f, 360.0f, Metal);

	AddBox(TEXT("BDoorLeft"), 47.5f, 14.0f, 0.8f, 2.8f, 360.0f, Metal);
	AddBox(TEXT("BDoorRight"), 47.5f, 18.8f, 0.8f, 2.8f, 360.0f, Metal);
	AddBox(TEXT("BDefaultBoxes"), 52.0f, 12.2f, 3.0f, 2.6f, 130.0f, Crate);
	AddBox(TEXT("BBackBox"), 57.0f, 16.0f, 2.6f, 3.0f, 170.0f, Crate);
	AddBox(TEXT("TunnelCrates"), 50.4f, 35.5f, 2.8f, 1.8f, 120.0f, Crate);

	AddBox(TEXT("LongCarBody"), 9.0f, 20.5f, 3.4f, 1.7f, 86.0f, FLinearColor(0.25f, 0.20f, 0.16f, 1.0f));
	AddBox(TEXT("LongCarCabin"), 9.2f, 20.5f, 1.7f, 1.45f, 134.0f, FLinearColor(0.15f, 0.17f, 0.18f, 1.0f));
	AddCylinder(TEXT("LongCarWheelA"), 7.7f, 19.65f, 0.32f, 34.0f, Metal);
	AddCylinder(TEXT("LongCarWheelB"), 10.3f, 19.65f, 0.32f, 34.0f, Metal);
	AddCylinder(TEXT("LongCarWheelC"), 7.7f, 21.35f, 0.32f, 34.0f, Metal);
	AddCylinder(TEXT("LongCarWheelD"), 10.3f, 21.35f, 0.32f, 34.0f, Metal);

	AddCylinder(TEXT("BBarrelA"), 54.0f, 17.5f, 0.42f, 92.0f, Metal);
	AddCylinder(TEXT("BBarrelB"), 54.8f, 17.6f, 0.42f, 92.0f, Metal);
	AddCylinder(TEXT("AStackBarrelA"), 21.2f, 8.8f, 0.38f, 86.0f, Metal);
	AddCylinder(TEXT("AStackBarrelB"), 21.9f, 8.9f, 0.38f, 86.0f, Metal);

	AddLabel(TEXT("LabelTSpawn"), TEXT("T SPAWN"), 31.5f, 58.0f, 18.0f, 180.0f, FColor(238, 207, 145));
	AddLabel(TEXT("LabelLong"), TEXT("LONG A"), 8.0f, 31.0f, 18.0f, 90.0f, FColor(238, 207, 145));
	AddLabel(TEXT("LabelMid"), TEXT("MID"), 35.5f, 29.0f, 18.0f, 0.0f, FColor(238, 207, 145));
	AddLabel(TEXT("LabelA"), TEXT("A"), 23.0f, 7.0f, 18.0f, 180.0f, FColor(220, 58, 43));
	AddLabel(TEXT("LabelB"), TEXT("B"), 55.0f, 15.0f, 18.0f, 90.0f, FColor(74, 122, 240));
}

void ACSBetauDust2Blockout::AddTrainingRangeProps()
{
	AddBox(TEXT("RangeSandbagsA"), 28.0f, 50.6f, 2.8f, 0.7f, 74.0f, FLinearColor(0.46f, 0.38f, 0.24f, 1.0f));
	AddBox(TEXT("RangeSandbagsB"), 31.0f, 50.4f, 2.8f, 0.7f, 74.0f, FLinearColor(0.46f, 0.38f, 0.24f, 1.0f));
	AddBox(TEXT("RangeSandbagsC"), 34.0f, 50.6f, 2.8f, 0.7f, 74.0f, FLinearColor(0.46f, 0.38f, 0.24f, 1.0f));
	AddBox(TEXT("RangeLowCoverA"), 26.0f, 47.6f, 1.5f, 1.0f, 92.0f, Crate);
	AddBox(TEXT("RangeLowCoverB"), 36.8f, 47.2f, 1.5f, 1.0f, 92.0f, Crate);
	AddBox(TEXT("RangeBackWall"), 31.5f, 44.0f, 12.5f, 0.55f, 170.0f, Concrete);
	AddLabel(TEXT("LabelTraining"), TEXT("RANGE"), 31.4f, 51.7f, 18.0f, 180.0f, FColor(225, 225, 205));
}

void ACSBetauDust2Blockout::AddBox(FName Name, float GridX, float GridY, float SizeX, float SizeY, float Height, const FLinearColor& Color)
{
	if (!CubeMesh)
	{
		return;
	}

	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this, Name);
	Component->SetStaticMesh(CubeMesh);
	Component->SetupAttachment(SceneRoot);
	Component->RegisterComponent();
	Component->SetWorldLocation(FVector(GridX * CellSize, GridY * CellSize, Height * 0.5f));
	Component->SetWorldScale3D(FVector(SizeX * CellSize / 100.0f, SizeY * CellSize / 100.0f, Height / 100.0f));
	Component->SetCollisionProfileName(TEXT("BlockAll"));
	Component->SetMobility(EComponentMobility::Static);

	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Component->GetMaterial(0), this);
	if (Material)
	{
		Material->SetVectorParameterValue(TEXT("Color"), Color);
		Material->SetVectorParameterValue(TEXT("BaseColor"), Color);
		Component->SetMaterial(0, Material);
	}

	GeneratedMeshes.Add(Component);
}

void ACSBetauDust2Blockout::AddCylinder(FName Name, float GridX, float GridY, float RadiusCells, float Height, const FLinearColor& Color)
{
	if (!CylinderMesh)
	{
		return;
	}

	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this, Name);
	Component->SetStaticMesh(CylinderMesh);
	Component->SetupAttachment(SceneRoot);
	Component->RegisterComponent();
	Component->SetWorldLocation(FVector(GridX * CellSize, GridY * CellSize, Height * 0.5f));
	Component->SetWorldScale3D(FVector(RadiusCells * CellSize / 50.0f, RadiusCells * CellSize / 50.0f, Height / 100.0f));
	Component->SetCollisionProfileName(TEXT("BlockAll"));
	Component->SetMobility(EComponentMobility::Static);

	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Component->GetMaterial(0), this);
	if (Material)
	{
		Material->SetVectorParameterValue(TEXT("Color"), Color);
		Material->SetVectorParameterValue(TEXT("BaseColor"), Color);
		Component->SetMaterial(0, Material);
	}

	GeneratedMeshes.Add(Component);
}

void ACSBetauDust2Blockout::AddFloorPlate(FName Name, float GridX, float GridY, float SizeX, float SizeY, const FLinearColor& Color)
{
	AddBox(Name, GridX, GridY, SizeX, SizeY, 8.0f, Color);
	if (GeneratedMeshes.Num() > 0)
	{
		UStaticMeshComponent* Plate = GeneratedMeshes.Last();
		Plate->SetWorldLocation(FVector(GridX * CellSize, GridY * CellSize, 8.0f));
	}
}

void ACSBetauDust2Blockout::AddLabel(FName Name, const FString& Text, float GridX, float GridY, float Height, float YawDegrees, const FColor& Color)
{
	UTextRenderComponent* Label = NewObject<UTextRenderComponent>(this, Name);
	Label->SetupAttachment(SceneRoot);
	Label->RegisterComponent();
	Label->SetWorldLocation(FVector(GridX * CellSize, GridY * CellSize, Height + 4.0f));
	Label->SetWorldRotation(FRotator(90.0f, YawDegrees, 0.0f));
	Label->SetText(FText::FromString(Text));
	Label->SetTextRenderColor(Color);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetVerticalAlignment(EVRTA_TextCenter);
	Label->SetWorldSize(92.0f);
	Label->SetMobility(EComponentMobility::Static);
	GeneratedLabels.Add(Label);
}
