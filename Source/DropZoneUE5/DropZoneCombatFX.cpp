#include "DropZoneCombatFX.h"
#include "DropZoneHUD.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWaveProcedural.h"

// ============================================================================
// ADropZoneBullet - Real parabolic ballistic projectile with glowing tracer
// ============================================================================

ADropZoneBullet::ADropZoneBullet()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	TracerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TracerMesh"));
	TracerMesh->SetupAttachment(Root);
	TracerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TracerMesh->SetCastShadow(false);

	if (UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")))
	{
		TracerMesh->SetStaticMesh(Cyl);
		TracerMesh->SetRelativeScale3D(FVector(0.035f, 0.035f, 1.8f));
		TracerMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
	}
}

void ADropZoneBullet::InitBullet(const FVector& StartLoc, const FVector& InitialVel, float InGravityScale,
	AActor* InOwnerPawn, TWeakObjectPtr<ADropZoneHUD> InHUD)
{
	SetActorLocation(StartLoc);
	Velocity = InitialVel;
	GravityScale = InGravityScale;
	OwnerPawn = InOwnerPawn;
	HUD = InHUD;
	SetActorRotation(Velocity.Rotation());

	IgnoredActors.Reset();
	if (InOwnerPawn)
	{
		IgnoredActors.Add(InOwnerPawn);
		InOwnerPawn->GetAttachedActors(IgnoredActors, false, true);
	}

	if (UMaterial* BaseMat = LoadObject<UMaterial>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(BaseMat, this))
		{
			Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(28.0f, 16.0f, 3.0f, 1.0f));
			TracerMesh->SetMaterial(0, Mat);
		}
	}
}

void ADropZoneBullet::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	LifeTimer += DeltaTime;
	if (LifeTimer > 2.2f)
	{
		Destroy();
		return;
	}

	const FVector Pos = GetActorLocation();
	Velocity.Z -= 980.0f * GravityScale * DeltaTime;
	const FVector NextPos = Pos + Velocity * DeltaTime;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(PUBGBullet), true);
	Params.AddIgnoredActors(IgnoredActors);

	FHitResult Hit;
	if (UWorld* World = GetWorld())
	{
		if (World->LineTraceSingleByChannel(Hit, Pos, NextPos, ECC_Visibility, Params))
		{
			ADropZoneVfxBurst::SpawnImpact(World, Hit.ImpactPoint, Hit.ImpactNormal);

			if (AActor* HitActor = Hit.GetActor())
			{
				if (HitActor->ActorHasTag(TEXT("DropZoneTarget")) && HUD.IsValid())
				{
					const bool bHead = (Hit.ImpactPoint.Z > HitActor->GetActorLocation().Z + 45.0f);
					HUD->NotifyTargetHit(bHead);
				}
			}

			Destroy();
			return;
		}
	}

	SetActorLocation(NextPos);
	SetActorRotation(Velocity.Rotation());
}

// ============================================================================
// ADropZoneVfxBurst - Muzzle flash + smoke & Impact sparks + dust
// ============================================================================

ADropZoneVfxBurst::ADropZoneVfxBurst()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	FlashMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FlashMesh"));
	FlashMesh->SetupAttachment(Root);
	FlashMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FlashMesh->SetCastShadow(false);

	SmokeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SmokeMesh"));
	SmokeMesh->SetupAttachment(Root);
	SmokeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SmokeMesh->SetCastShadow(false);

	FlashLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FlashLight"));
	FlashLight->SetupAttachment(Root);
	FlashLight->SetIntensity(9000.0f);
	FlashLight->SetAttenuationRadius(360.0f);
	FlashLight->SetLightColor(FLinearColor(1.0f, 0.65f, 0.22f));
	FlashLight->SetCastShadows(false);

	if (UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
	{
		FlashMesh->SetStaticMesh(Sphere);
		SmokeMesh->SetStaticMesh(Sphere);
	}
}

void ADropZoneVfxBurst::SetupBurst(bool bMuzzle, const FRotator& Rot)
{
	bIsMuzzle = bMuzzle;
	MaxAge = bMuzzle ? 0.30f : 0.26f;
	SetActorRotation(Rot);

	if (UMaterial* BaseMat = LoadObject<UMaterial>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		if (UMaterialInstanceDynamic* FlashMat = UMaterialInstanceDynamic::Create(BaseMat, this))
		{
			FlashMat->SetVectorParameterValue(TEXT("Color"), bMuzzle ? FLinearColor(36.0f, 20.0f, 4.0f, 1.0f) : FLinearColor(28.0f, 12.0f, 2.0f, 1.0f));
			FlashMesh->SetMaterial(0, FlashMat);
		}
		if (UMaterialInstanceDynamic* SmokeMat = UMaterialInstanceDynamic::Create(BaseMat, this))
		{
			SmokeMat->SetVectorParameterValue(TEXT("Color"), bMuzzle ? FLinearColor(0.55f, 0.55f, 0.58f, 1.0f) : FLinearColor(0.45f, 0.42f, 0.36f, 1.0f));
			SmokeMesh->SetMaterial(0, SmokeMat);
		}
	}

	FlashMesh->SetRelativeScale3D(bMuzzle ? FVector(0.24f, 0.14f, 0.14f) : FVector(0.18f));
	SmokeMesh->SetRelativeScale3D(FVector(0.14f));
}

void ADropZoneVfxBurst::SpawnMuzzleFlash(UWorld* World, const FVector& Loc, const FRotator& Rot)
{
	if (!World) return;
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ADropZoneVfxBurst* Fx = World->SpawnActor<ADropZoneVfxBurst>(Loc, Rot, SP))
	{
		Fx->SetupBurst(true, Rot);
	}
}

void ADropZoneVfxBurst::SpawnImpact(UWorld* World, const FVector& Loc, const FVector& Normal)
{
	if (!World) return;
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FRotator Rot = Normal.Rotation();
	if (ADropZoneVfxBurst* Fx = World->SpawnActor<ADropZoneVfxBurst>(Loc + Normal * 4.0f, Rot, SP))
	{
		Fx->SetupBurst(false, Rot);
	}
}

void ADropZoneVfxBurst::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Age += DeltaTime;
	if (Age >= MaxAge)
	{
		Destroy();
		return;
	}

	// Flash disappears rapidly in first 70ms
	const float FlashAlpha = FMath::Clamp(1.0f - (Age / 0.075f), 0.0f, 1.0f);
	FlashMesh->SetVisibility(FlashAlpha > 0.01f);
	FlashMesh->SetRelativeScale3D(FVector(bIsMuzzle ? 0.28f : 0.22f, 0.14f, 0.14f) * FlashAlpha);
	FlashLight->SetIntensity(9000.0f * FlashAlpha);

	// Smoke expands and rises
	const float SmokeT = Age / MaxAge;
	const float SmokeScale = FMath::Lerp(0.14f, bIsMuzzle ? 0.55f : 0.48f, SmokeT);
	SmokeMesh->SetRelativeScale3D(FVector(SmokeScale));
	SmokeMesh->SetRelativeLocation(FVector(SmokeT * 28.0f, 0.0f, SmokeT * 22.0f));
}

// ============================================================================
// FDropZoneAudio - Synthesized 16-bit PCM Sound Effects via USoundWaveProcedural
// ============================================================================

static void PlayGeneratedPCM(UObject* WorldContext, const TArray<int16>& Samples, float Volume, float Pitch)
{
	if (!WorldContext || Samples.Num() == 0) return;

	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(GetTransientPackage());
	if (!Wave) return;

	Wave->SetSampleRate(22050);
	Wave->NumChannels = 1;
	Wave->Duration = static_cast<float>(Samples.Num()) / 22050.0f;
	Wave->SoundGroup = SOUNDGROUP_Effects;
	Wave->bLooping = false;
	Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));

	UGameplayStatics::PlaySound2D(WorldContext, Wave, Volume, Pitch);
}

void FDropZoneAudio::PlayGunshot(UObject* WorldContext, const FString& WeaponId)
{
	FString SfxPath = TEXT("/Game/DropZoneAssets/Audio/SFX_M416.SFX_M416");
	if (WeaponId == TEXT("akm"))        SfxPath = TEXT("/Game/DropZoneAssets/Audio/SFX_AKM.SFX_AKM");
	else if (WeaponId == TEXT("ump"))   SfxPath = TEXT("/Game/DropZoneAssets/Audio/SFX_UMP45.SFX_UMP45");
	else if (WeaponId == TEXT("k98"))   SfxPath = TEXT("/Game/DropZoneAssets/Audio/SFX_K98k.SFX_K98k");
	else if (WeaponId == TEXT("s1897")) SfxPath = TEXT("/Game/DropZoneAssets/Audio/SFX_S1897.SFX_S1897");

	if (USoundWave* RealWave = LoadObject<USoundWave>(nullptr, *SfxPath))
	{
		UGameplayStatics::PlaySound2D(WorldContext, RealWave, 1.0f, FMath::FRandRange(0.96f, 1.04f));
		return;
	}

	const int32 SR = 22050;
	float Dur = 0.18f;
	float PunchFreq = 140.0f;
	float Decay = 24.0f;
	float Vol = 0.95f;

	if (WeaponId == TEXT("akm"))      { Dur = 0.22f; PunchFreq = 115.0f; Decay = 19.0f; }
	else if (WeaponId == TEXT("ump")) { Dur = 0.14f; PunchFreq = 195.0f; Decay = 32.0f; Vol = 0.85f; }
	else if (WeaponId == TEXT("k98")) { Dur = 0.30f; PunchFreq = 95.0f;  Decay = 13.0f; Vol = 1.0f; }
	else if (WeaponId == TEXT("s1897")) { Dur = 0.28f; PunchFreq = 85.0f; Decay = 14.0f; Vol = 1.0f; }

	const int32 Count = FMath::RoundToInt(SR * Dur);
	TArray<int16> Samples;
	Samples.SetNumUninitialized(Count);

	uint32 Seed = static_cast<uint32>(FPlatformTime::Cycles());
	for (int32 i = 0; i < Count; ++i)
	{
		const float t = static_cast<float>(i) / SR;
		Seed = Seed * 1664525u + 1013904223u;
		const float Noise = (static_cast<float>(Seed & 0xFFFF) / 32768.0f) - 1.0f;

		const float Crack = (t < 0.015f) ? (1.0f - t / 0.015f) : 0.0f;
		const float Boom = FMath::Sin(2.0f * PI * PunchFreq * FMath::Exp(-t * 14.0f) * t) * FMath::Exp(-t * 18.0f);
		const float Tail = Noise * FMath::Exp(-t * Decay);
		const float S = FMath::Clamp((Crack * 0.65f + Boom * 0.55f + Tail * 0.85f), -1.0f, 1.0f);
		Samples[i] = static_cast<int16>(S * 29000.0f);
	}

	PlayGeneratedPCM(WorldContext, Samples, Vol, FMath::FRandRange(0.95f, 1.05f));
}

void FDropZoneAudio::PlayReload(UObject* WorldContext)
{
	if (USoundWave* RealWave = LoadObject<USoundWave>(nullptr, TEXT("/Game/DropZoneAssets/Audio/SFX_Reload.SFX_Reload")))
	{
		UGameplayStatics::PlaySound2D(WorldContext, RealWave, 0.90f, 1.0f);
		return;
	}

	const int32 SR = 22050;
	const int32 Count = FMath::RoundToInt(SR * 0.24f);
	TArray<int16> Samples;
	Samples.SetNumZeroed(Count);

	for (int32 i = 0; i < Count; ++i)
	{
		const float t = static_cast<float>(i) / SR;
		float Click = 0.0f;
		if (t < 0.03f)
		{
			Click = FMath::Sin(2.0f * PI * 920.0f * t) * FMath::Exp(-t * 110.0f);
		}
		else if (t > 0.14f && t < 0.19f)
		{
			const float dt = t - 0.14f;
			Click = FMath::Sin(2.0f * PI * 1280.0f * dt) * FMath::Exp(-dt * 95.0f);
		}
		Samples[i] = static_cast<int16>(FMath::Clamp(Click, -1.0f, 1.0f) * 20000.0f);
	}

	PlayGeneratedPCM(WorldContext, Samples, 0.75f, 1.0f);
}

void FDropZoneAudio::PlayHitmarker(UObject* WorldContext, bool bHeadshot)
{
	const int32 SR = 22050;
	const int32 Count = FMath::RoundToInt(SR * 0.09f);
	TArray<int16> Samples;
	Samples.SetNumUninitialized(Count);

	const float Freq = bHeadshot ? 1950.0f : 1350.0f;
	for (int32 i = 0; i < Count; ++i)
	{
		const float t = static_cast<float>(i) / SR;
		const float S = FMath::Sin(2.0f * PI * Freq * t) * FMath::Exp(-t * 55.0f);
		Samples[i] = static_cast<int16>(FMath::Clamp(S, -1.0f, 1.0f) * 24000.0f);
	}

	PlayGeneratedPCM(WorldContext, Samples, 0.90f, 1.0f);
}

void FDropZoneAudio::PlayFootstep(UObject* WorldContext, bool bOnRoad)
{
	const TCHAR* Path = bOnRoad
		? TEXT("/Game/DropZoneAssets/Audio/SFX_StepStone.SFX_StepStone")
		: TEXT("/Game/DropZoneAssets/Audio/SFX_StepSand.SFX_StepSand");
	if (USoundWave* StepWave = LoadObject<USoundWave>(nullptr, Path))
	{
		UGameplayStatics::PlaySound2D(WorldContext, StepWave, 0.55f, FMath::FRandRange(0.90f, 1.10f));
	}
}
