#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DropZoneCombatFX.generated.h"

class ADropZoneHUD;
class UPointLightComponent;
class UStaticMeshComponent;

UCLASS()
class DROPZONEUE5_API ADropZoneBullet : public AActor
{
	GENERATED_BODY()

public:
	ADropZoneBullet();

	void InitBullet(const FVector& StartLoc, const FVector& InitialVel, float InGravityScale,
		AActor* InOwnerPawn, TWeakObjectPtr<ADropZoneHUD> InHUD);

	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> TracerMesh;

	FVector Velocity = FVector::ZeroVector;
	float GravityScale = 1.0f;
	float LifeTimer = 0.0f;

	UPROPERTY() TWeakObjectPtr<AActor> OwnerPawn;
	TWeakObjectPtr<ADropZoneHUD> HUD;
	TArray<AActor*> IgnoredActors;
};

UCLASS()
class DROPZONEUE5_API ADropZoneVfxBurst : public AActor
{
	GENERATED_BODY()

public:
	ADropZoneVfxBurst();

	static void SpawnMuzzleFlash(UWorld* World, const FVector& Loc, const FRotator& Rot);
	static void SpawnImpact(UWorld* World, const FVector& Loc, const FVector& Normal);

	virtual void Tick(float DeltaTime) override;

private:
	void SetupBurst(bool bMuzzle, const FRotator& Rot);

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> FlashMesh;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> SmokeMesh;
	UPROPERTY() TObjectPtr<UPointLightComponent> FlashLight;

	bool bIsMuzzle = true;
	float Age = 0.0f;
	float MaxAge = 0.30f;
};

class DROPZONEUE5_API FDropZoneAudio
{
public:
	static void PlayGunshot(UObject* WorldContext, const FString& WeaponId);
	static void PlayReload(UObject* WorldContext);
	static void PlayHitmarker(UObject* WorldContext, bool bHeadshot);
	static void PlayFootstep(UObject* WorldContext, bool bOnRoad);
};
