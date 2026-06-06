#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CSBetauDust2Blockout.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class USkyLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class CSBETAUUE_API ACSBetauDust2Blockout : public AActor
{
	GENERATED_BODY()

public:
	ACSBetauDust2Blockout();

protected:
	virtual void BeginPlay() override;

private:
	static constexpr int32 GridSize = 64;
	static constexpr float CellSize = 200.0f;
	static constexpr float WallHeight = 340.0f;

	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> GeneratedMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> GeneratedLabels;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> SunLight;

	UPROPERTY()
	TObjectPtr<USkyLightComponent> SkyLight;

	UPROPERTY()
	TObjectPtr<UExponentialHeightFogComponent> HeightFog;

	void GenerateMap();
	void ClearGeneratedMeshes();
	void CarveRect(bool Walkable[GridSize][GridSize], int32 MinX, int32 MinY, int32 MaxX, int32 MaxY) const;
	void EmitGridWalls(bool Walkable[GridSize][GridSize]);
	void AddDust2Landmarks();
	void AddTrainingRangeProps();
	void AddBox(FName Name, float GridX, float GridY, float SizeX, float SizeY, float Height, const FLinearColor& Color);
	void AddCylinder(FName Name, float GridX, float GridY, float RadiusCells, float Height, const FLinearColor& Color);
	void AddFloorPlate(FName Name, float GridX, float GridY, float SizeX, float SizeY, const FLinearColor& Color);
	void AddLabel(FName Name, const FString& Text, float GridX, float GridY, float Height, float YawDegrees, const FColor& Color);
};
