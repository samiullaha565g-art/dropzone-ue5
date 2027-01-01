#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DropZoneTypes.h"
#include "DropZoneLoot.generated.h"

class UStaticMeshComponent;
class USkeletalMeshComponent;

UCLASS()
class DROPZONEUE5_API ADropZoneLoot : public AActor
{
	GENERATED_BODY()

public:
	ADropZoneLoot();

	virtual void Tick(float DeltaTime) override;

	void InitLoot(const FDropZoneLootInfo& InInfo);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UStaticMeshComponent> RingMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UStaticMeshComponent> BoxMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<USkeletalMeshComponent> WeaponMesh;

	UPROPERTY(BlueprintReadWrite)
	FDropZoneLootInfo LootInfo;

private:
	float BaseZ = 0.0f;
	float Phase = 0.0f;
};
