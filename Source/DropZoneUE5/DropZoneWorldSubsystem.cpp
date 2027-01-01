#include "DropZoneWorldSubsystem.h"
#include "DropZoneHUD.h"
#include "DropZoneLoot.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

static void ApplyColorMat(UStaticMeshComponent* Comp, const FLinearColor& Col, UObject* Outer)
{
	if (!Comp) return;
	if (UMaterial* BaseMat = LoadObject<UMaterial>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(BaseMat, Outer);
		if (Mat)
		{
			Mat->SetVectorParameterValue(TEXT("Color"), Col);
			for (int32 i = 0; i < Comp->GetNumMaterials(); ++i)
			{
				Comp->SetMaterial(i, Mat);
			}
		}
	}
}

static AStaticMeshActor* SpawnBoxActor(UWorld* World, const FVector& Loc, const FVector& Scale, const FLinearColor& Col, bool bCollide = true)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(Loc, FRotator::ZeroRotator, Params);
	if (!Actor) return nullptr;
	if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
	{
		UStaticMeshComponent* MC = Actor->GetStaticMeshComponent();
		MC->SetMobility(EComponentMobility::Static);
		MC->SetStaticMesh(Cube);
		MC->SetWorldScale3D(Scale);
		MC->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		ApplyColorMat(MC, Col, World);
	}
	return Actor;
}

UTexture2D* UDropZoneWorldSubsystem::CreateProceduralTexture(UObject* Outer, int32 Size, const FColor& BaseA, const FColor& BaseB, int32 Seed)
{
	UTexture2D* Tex = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8);
	if (!Tex) return nullptr;
	FRandomStream Rng(Seed);
	FTexture2DMipMap& Mip = Tex->GetPlatformData()->Mips[0];
	FColor* Data = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
	for (int32 i = 0; i < Size * Size; ++i)
	{
		const float T = Rng.FRand();
		Data[i] = FColor(
			FMath::Lerp(BaseA.R, BaseB.R, T),
			FMath::Lerp(BaseA.G, BaseB.G, T),
			FMath::Lerp(BaseA.B, BaseB.B, T),
			255
		);
	}
	Mip.BulkData.Unlock();
	Tex->UpdateResource();
	return Tex;
}

void UDropZoneWorldSubsystem::SpawnLootItem(UWorld* World, const FVector& Loc, EDropZoneLootType Type, const FString& SubId, const FString& Name, int32 Qty, const FLinearColor& Tint)
{
	if (!World) return;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ADropZoneLoot* Loot = World->SpawnActor<ADropZoneLoot>(Loc, FRotator::ZeroRotator, Params))
	{
		FDropZoneLootInfo Info;
		Info.Type = Type;
		Info.SubId = SubId;
		Info.DisplayName = Name;
		Info.Quantity = Qty;
		Info.Tint = Tint;
		Loot->InitLoot(Info);
	}
}

void UDropZoneWorldSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	UWorld* World = &InWorld;
	UpgradeGraphicsAndWorld(World);
	SpawnInitialLootAndTargets(World);

	FTimerHandle Handle;
	World->GetTimerManager().SetTimer(Handle, [this, World]()
	{
		SetupPUBGHUDAndUI(World);
	}, 0.15f, false);
}

void UDropZoneWorldSubsystem::UpgradeGraphicsAndWorld(UWorld* World)
{
	if (!World) return;

	// 1. Remove SkyAtmosphere actors to eliminate mobile red warning text and replace with crisp mobile sky dome
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), FoundActors);
	for (AActor* A : FoundActors)
	{
		if (!A) continue;
		if (USkyAtmosphereComponent* SkyComp = A->FindComponentByClass<USkyAtmosphereComponent>())
		{
			SkyComp->DestroyComponent();
		}
		if (A->GetName().Contains(TEXT("SkyAtmosphere")))
		{
			A->Destroy();
		}
	}

	// Spawn Mobile Sky Sphere (bright natural daylight sky)
	FActorSpawnParameters SkyParams;
	SkyParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AStaticMeshActor* Sky = World->SpawnActor<AStaticMeshActor>(FVector::ZeroVector, FRotator::ZeroRotator, SkyParams))
	{
		if (UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
		{
			UStaticMeshComponent* MC = Sky->GetStaticMeshComponent();
			MC->SetStaticMesh(Sphere);
			MC->SetWorldScale3D(FVector(-1200.0f, -1200.0f, -1200.0f));
			MC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			MC->SetCastShadow(false);
			ApplyColorMat(MC, FLinearColor(0.28f, 0.56f, 0.88f), World);
		}
	}

	// Crisp Directional Sunlight
	if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector(0, 0, 5000), FRotator(-46.0f, 35.0f, 0.0f), SkyParams))
	{
		if (UDirectionalLightComponent* LC = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
		{
			LC->SetIntensity(3.2f);
			LC->SetLightColor(FLinearColor(1.0f, 0.95f, 0.86f));
			LC->SetCastShadows(true);
		}
	}

	// 2. Replace orange/checkerboard prototype floor & blocks with natural grass / concrete / olive metal
	TArray<AActor*> MeshActors;
	UGameplayStatics::GetAllActorsOfClass(World, AStaticMeshActor::StaticClass(), MeshActors);
	for (AActor* A : MeshActors)
	{
		AStaticMeshActor* SMA = Cast<AStaticMeshActor>(A);
		if (!SMA || !SMA->GetStaticMeshComponent()) continue;
		const FString N = SMA->GetName();
		const FVector Sc = SMA->GetActorScale3D();
		if (N.Contains(TEXT("Floor")) || Sc.X > 15.0f || Sc.Y > 15.0f)
		{
			ApplyColorMat(SMA->GetStaticMeshComponent(), FLinearColor(0.14f, 0.23f, 0.09f), World);
		}
		else if (N.Contains(TEXT("Crate")) || N.Contains(TEXT("Box")))
		{
			ApplyColorMat(SMA->GetStaticMeshComponent(), FLinearColor(0.32f, 0.22f, 0.12f), World);
		}
		else if (N.Contains(TEXT("Barrel")))
		{
			ApplyColorMat(SMA->GetStaticMeshComponent(), FLinearColor(0.22f, 0.30f, 0.20f), World);
		}
		else if (!N.Contains(TEXT("Sphere")))
		{
			ApplyColorMat(SMA->GetStaticMeshComponent(), FLinearColor(0.38f, 0.37f, 0.34f), World);
		}
	}

	// 3. Build Asphalt Crossroad + Dashed Lines + Cover Crates + Trees around Playground
	SpawnBoxActor(World, FVector(0.0f, 0.0f, 2.0f), FVector(120.0f, 9.0f, 0.06f), FLinearColor(0.08f, 0.09f, 0.10f), false);
	SpawnBoxActor(World, FVector(0.0f, 0.0f, 2.5f), FVector(9.0f, 120.0f, 0.06f), FLinearColor(0.08f, 0.09f, 0.10f), false);
	for (int32 i = -50; i <= 50; i += 10)
	{
		if (FMath::Abs(i) < 8) continue;
		SpawnBoxActor(World, FVector(i * 100.0f, 0.0f, 5.5f), FVector(3.2f, 0.24f, 0.02f), FLinearColor(0.85f, 0.80f, 0.55f), false);
		SpawnBoxActor(World, FVector(0.0f, i * 100.0f, 5.5f), FVector(0.24f, 3.2f, 0.02f), FLinearColor(0.85f, 0.80f, 0.55f), false);
	}

	// Tactical Trees around perimeter & forest flanks
	UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Cone = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (Cyl && Cone)
	{
		const FVector TreeSpots[] = {
			FVector(1800, 1400, 0), FVector(2600, -1500, 0), FVector(-2200, 1800, 0), FVector(-2800, -2100, 0),
			FVector(3500, 2200, 0), FVector(-3600, 2600, 0), FVector(1500, -3200, 0), FVector(-1700, 3400, 0),
			FVector(4200, -900, 0), FVector(-4100, -1100, 0), FVector(900, 4100, 0), FVector(-900, -4200, 0)
		};
		for (const FVector& TP : TreeSpots)
		{
			if (AStaticMeshActor* Trunk = World->SpawnActor<AStaticMeshActor>(TP + FVector(0, 0, 160), FRotator::ZeroRotator, SkyParams))
			{
				Trunk->GetStaticMeshComponent()->SetStaticMesh(Cyl);
				Trunk->GetStaticMeshComponent()->SetWorldScale3D(FVector(0.42f, 0.42f, 3.2f));
				ApplyColorMat(Trunk->GetStaticMeshComponent(), FLinearColor(0.20f, 0.12f, 0.06f), World);
			}
			for (int32 L = 0; L < 2; ++L)
			{
				if (AStaticMeshActor* Leaf = World->SpawnActor<AStaticMeshActor>(TP + FVector(0, 0, 340 + L * 140), FRotator::ZeroRotator, SkyParams))
				{
					Leaf->GetStaticMeshComponent()->SetStaticMesh(Cone);
					const float R = 2.6f - L * 0.6f;
					Leaf->GetStaticMeshComponent()->SetWorldScale3D(FVector(R, R, 2.4f));
					ApplyColorMat(Leaf->GetStaticMeshComponent(), FLinearColor(0.08f, 0.22f + L * 0.04f, 0.05f), World);
				}
			}
		}
	}
}

void UDropZoneWorldSubsystem::SetupPUBGHUDAndUI(UWorld* World)
{
	if (!World) return;
	// Clear ALS PC/Xbox debug widget overlay
	UWidgetLayoutLibrary::RemoveAllWidgets(World);

	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		PC->ActivateTouchInterface(nullptr);
		PC->ClientSetHUD(ADropZoneHUD::StaticClass());
	}
}

void UDropZoneWorldSubsystem::SpawnInitialLootAndTargets(UWorld* World)
{
	if (!World) return;
	const FLinearColor Gold(0.95f, 0.72f, 0.18f);
	const FLinearColor Amber(0.95f, 0.55f, 0.15f);
	const FLinearColor Cyan(0.20f, 0.78f, 0.95f);
	const FLinearColor Green(0.25f, 0.85f, 0.42f);

	// Weapons & Ammo right near player spawn + around compound
	SpawnLootItem(World, FVector(280, -180, 10), EDropZoneLootType::Weapon, TEXT("m416"), TEXT("M416 (5.56mm)"), 1, Gold);
	SpawnLootItem(World, FVector(280, 180, 10), EDropZoneLootType::Weapon, TEXT("akm"), TEXT("AKM (7.62mm)"), 1, Gold);
	SpawnLootItem(World, FVector(520, 0, 10), EDropZoneLootType::Ammo, TEXT("556"), TEXT("5.56mm Ammo x90"), 90, Amber);
	SpawnLootItem(World, FVector(520, -240, 10), EDropZoneLootType::Ammo, TEXT("762"), TEXT("7.62mm Ammo x60"), 60, Amber);
	SpawnLootItem(World, FVector(-350, 320, 10), EDropZoneLootType::Weapon, TEXT("ump"), TEXT("UMP45 (.45/9mm)"), 1, Gold);
	SpawnLootItem(World, FVector(-350, -320, 10), EDropZoneLootType::Weapon, TEXT("k98"), TEXT("Kar98k (7.62mm)"), 1, Gold);
	SpawnLootItem(World, FVector(850, 420, 10), EDropZoneLootType::Weapon, TEXT("s1897"), TEXT("S1897 Shotgun"), 1, Gold);
	SpawnLootItem(World, FVector(420, 340, 10), EDropZoneLootType::Scope, TEXT("4"), TEXT("4x ACOG Scope"), 4, Cyan);
	SpawnLootItem(World, FVector(-420, 120, 10), EDropZoneLootType::Scope, TEXT("6"), TEXT("6x Sniper Scope"), 6, Cyan);
	SpawnLootItem(World, FVector(160, 420, 10), EDropZoneLootType::Helmet, TEXT("3"), TEXT("Spetsnaz Helmet Lv3"), 3, Green);
	SpawnLootItem(World, FVector(160, -420, 10), EDropZoneLootType::Vest, TEXT("3"), TEXT("Military Vest Lv3"), 3, Green);
	SpawnLootItem(World, FVector(650, -350, 10), EDropZoneLootType::Heal, TEXT("med"), TEXT("First Aid Kit"), 1, Green);
	SpawnLootItem(World, FVector(-650, -250, 10), EDropZoneLootType::Drink, TEXT("drink"), TEXT("Energy Drink"), 2, Cyan);

	// Tactical Shooting Targets (tagged "DropZoneTarget" so bullets register hits & kills!)
	const FVector TargetLocs[] = {
		FVector(1600, -400, 90), FVector(2200, 500, 90), FVector(-1800, 600, 90), FVector(1200, 1800, 90)
	};
	for (int32 i = 0; i < 4; ++i)
	{
		if (AStaticMeshActor* Tgt = SpawnBoxActor(World, TargetLocs[i], FVector(0.65f, 0.65f, 1.75f), FLinearColor(0.75f, 0.22f, 0.18f), true))
		{
			Tgt->Tags.Add(TEXT("DropZoneTarget"));
		}
	}
}
