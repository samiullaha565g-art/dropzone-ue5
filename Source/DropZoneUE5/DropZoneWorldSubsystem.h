#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "DropZoneTypes.h"
#include "DropZoneWorldSubsystem.generated.h"

class ADropZoneLoot;
class UTexture2D;

UCLASS()
class DROPZONEUE5_API UDropZoneWorldSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	static UTexture2D* CreateProceduralTexture(UObject* Outer, int32 Size, const FColor& BaseA, const FColor& BaseB, int32 Seed);
	static void SpawnLootItem(UWorld* World, const FVector& Loc, EDropZoneLootType Type, const FString& SubId, const FString& Name, int32 Qty, const FLinearColor& Tint);

private:
	void UpgradeGraphicsAndWorld(UWorld* World);
	void SetupPUBGHUDAndUI(UWorld* World);
	void SpawnInitialLootAndTargets(UWorld* World);
};
