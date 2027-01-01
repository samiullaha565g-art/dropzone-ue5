#include "DropZoneCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"

ADropZoneCharacter::ADropZoneCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		// Lighter, snappier PUBG Mobile-style response layered on top of ALS locomotion
		MoveComp->MaxAcceleration = MobileAcceleration;
		MoveComp->BrakingDecelerationWalking = MobileBrakingDeceleration;
		MoveComp->JumpZVelocity = MobileJumpZVelocity;
		MoveComp->AirControl = 0.35f;
		MoveComp->GroundFriction = 8.0f;
	}
}

void ADropZoneCharacter::BeginPlay()
{
	Super::BeginPlay();
}

EDropZoneSurface ADropZoneCharacter::DetectGroundSurface() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return EDropZoneSurface::Grass;
	}

	const FVector Start = GetActorLocation() + FVector(0.0f, 0.0f, 20.0f);
	const FVector End = GetActorLocation() - FVector(0.0f, 0.0f, 120.0f);

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GroundSurface), true, this);
	Params.bReturnPhysicalMaterial = true;

	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		if (const UPhysicalMaterial* PhysMat = Hit.PhysMaterial.Get())
		{
			switch (PhysMat->SurfaceType)
			{
			case SurfaceType1: return EDropZoneSurface::Road;
			case SurfaceType2: return EDropZoneSurface::Grass;
			case SurfaceType3: return EDropZoneSurface::Concrete;
			case SurfaceType4: return EDropZoneSurface::Wood;
			default: break;
			}
		}
	}
	return EDropZoneSurface::Grass;
}

void ADropZoneCharacter::FireBallisticRound(float MuzzleSpeedCmPerSec, float GravityScale)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FVector EyeLoc;
	FRotator EyeRot;
	GetActorEyesViewPoint(EyeLoc, EyeRot);

	// Swept parabolic ballistic simulation step (gravity = 980 cm/s^2)
	const float Dt = 0.02f;
	const FVector Gravity(0.0f, 0.0f, -980.0f * GravityScale);
	FVector Pos = EyeLoc + EyeRot.Vector() * 60.0f;
	FVector Vel = EyeRot.Vector() * MuzzleSpeedCmPerSec;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(BallisticTrace), true, this);
	for (int32 Step = 0; Step < 40; ++Step)
	{
		Vel += Gravity * Dt;
		const FVector NextPos = Pos + Vel * Dt;
		FHitResult Hit;
		if (World->LineTraceSingleByChannel(Hit, Pos, NextPos, ECC_Visibility, Params))
		{
			break;
		}
		Pos = NextPos;
	}
}
