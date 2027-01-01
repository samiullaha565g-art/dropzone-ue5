#include "DropZoneWorldSubsystem.h"
#include "DropZoneHUD.h"
#include "DropZoneLoot.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "TimerManager.h"

static float IslandHeightAt(float X, float Y)
{
	const float R = FMath::Sqrt(X * X + Y * Y);
	if (R < 3300.0f)
	{
		return 100.0f; // Flat central town plateau
	}
	const float HillWave =
		FMath::Sin(X * 0.00085f) * FMath::Cos(Y * 0.00085f) * 260.0f +
		FMath::Sin((X + Y) * 0.0014f) * 140.0f + 220.0f;
	const float HillBlend = FMath::Clamp((R - 3300.0f) / 1400.0f, 0.0f, 1.0f);
	float H = FMath::Lerp(100.0f, FMath::Max(120.0f, HillWave), HillBlend);

	// Coastal beach dropoff outside 6600cm
	if (R > 6600.0f)
	{
		const float CoastT = FMath::Clamp((R - 6600.0f) / 1800.0f, 0.0f, 1.0f);
		H = FMath::Lerp(H, -110.0f, CoastT * CoastT);
	}
	return H;
}

static void ApplyColorMat(UPrimitiveComponent* Comp, const FLinearColor& Col, UObject* Outer)
{
	if (!Comp) return;
	if (UMaterial* BaseMat = LoadObject<UMaterial>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(BaseMat, Outer))
		{
			Mat->SetVectorParameterValue(TEXT("Color"), Col);
			for (int32 i = 0; i < Comp->GetNumMaterials(); ++i)
			{
				Comp->SetMaterial(i, Mat);
			}
		}
	}
}

static float ComputeNormScale(UStaticMesh* Mesh, float TargetMaxCm)
{
	if (!Mesh) return 1.0f;
	const FVector Sz = Mesh->GetBounds().BoxExtent * 2.0f;
	const float MaxDim = FMath::Max3(Sz.X, Sz.Y, Sz.Z);
	return TargetMaxCm / FMath::Max(1.0f, MaxDim);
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
		MC->SetCastShadow(false);
		MC->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		ApplyColorMat(MC, Col, World);
	}
	return Actor;
}

UTexture2D* UDropZoneWorldSubsystem::CreateProceduralTexture(UObject* Outer, int32 Size, const FColor& BaseA, const FColor& BaseB, int32 Seed)
{
	return nullptr;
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

	// Remove any heavy SkyAtmosphere if present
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

	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// 1. Clean 60-FPS Sky Dome + Ocean + Mobile Sun & SkyLight
	if (AStaticMeshActor* Sky = World->SpawnActor<AStaticMeshActor>(FVector::ZeroVector, FRotator::ZeroRotator, SP))
	{
		if (UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
		{
			UStaticMeshComponent* MC = Sky->GetStaticMeshComponent();
			MC->SetStaticMesh(Sphere);
			MC->SetWorldScale3D(FVector(-1400.0f, -1400.0f, -1400.0f));
			MC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			MC->SetCastShadow(false);
			ApplyColorMat(MC, FLinearColor(0.30f, 0.58f, 0.92f), World);
		}
	}

	if (AStaticMeshActor* Ocean = World->SpawnActor<AStaticMeshActor>(FVector(0, 0, -45.0f), FRotator::ZeroRotator, SP))
	{
		if (UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")))
		{
			UStaticMeshComponent* MC = Ocean->GetStaticMeshComponent();
			MC->SetStaticMesh(Plane);
			MC->SetWorldScale3D(FVector(600.0f, 600.0f, 1.0f));
			MC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			MC->SetCastShadow(false);
			ApplyColorMat(MC, FLinearColor(0.05f, 0.22f, 0.42f), World);
		}
	}

	if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector(0, 0, 5000), FRotator(-46.0f, 35.0f, 0.0f), SP))
	{
		if (UDirectionalLightComponent* LC = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
		{
			LC->SetIntensity(2.1f);
			LC->SetLightColor(FLinearColor(1.0f, 0.95f, 0.88f));
			LC->SetCastShadows(true);
			LC->DynamicShadowDistanceMovableLight = 2600.0f;
			LC->DynamicShadowCascades = 1;
		}
	}

	if (ASkyLight* SkyLight = World->SpawnActor<ASkyLight>(FVector(0, 0, 1000), FRotator::ZeroRotator, SP))
	{
		if (USkyLightComponent* SLC = SkyLight->GetLightComponent())
		{
			SLC->SetIntensity(0.85f);
			SLC->bLowerHemisphereIsBlack = false;
			SLC->SetLowerHemisphereColor(FLinearColor(0.18f, 0.24f, 0.16f));
		}
	}

	// 2. Procedural 64x64 Sculpted Island Heightmap Terrain (180m x 180m)
	if (AActor* TerrainActor = World->SpawnActor<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, SP))
	{
		UProceduralMeshComponent* PMC = NewObject<UProceduralMeshComponent>(TerrainActor, TEXT("IslandTerrain"));
		PMC->RegisterComponent();
		TerrainActor->SetRootComponent(PMC);
		PMC->SetCastShadow(false);

		const int32 GridN = 64;
		const float HalfSpan = 8800.0f;
		const float Step = (HalfSpan * 2.0f) / GridN;

		TArray<FVector> Verts;
		TArray<int32> Tris;
		TArray<FVector> Normals;
		TArray<FVector2D> UVs;
		TArray<FColor> Colors;
		Verts.Reserve((GridN + 1) * (GridN + 1));
		Normals.Reserve((GridN + 1) * (GridN + 1));
		UVs.Reserve((GridN + 1) * (GridN + 1));
		Colors.Reserve((GridN + 1) * (GridN + 1));

		for (int32 iy = 0; iy <= GridN; ++iy)
		{
			const float Y = -HalfSpan + iy * Step;
			for (int32 ix = 0; ix <= GridN; ++ix)
			{
				const float X = -HalfSpan + ix * Step;
				const float Z = IslandHeightAt(X, Y);
				Verts.Add(FVector(X, Y, Z));

				const float Hx = IslandHeightAt(X + 40.0f, Y) - IslandHeightAt(X - 40.0f, Y);
				const float Hy = IslandHeightAt(X, Y + 40.0f) - IslandHeightAt(X, Y - 40.0f);
				Normals.Add(FVector(-Hx, -Hy, 80.0f).GetSafeNormal());
				UVs.Add(FVector2D(ix * 0.25f, iy * 0.25f));
				Colors.Add(FColor(38, 72, 26, 255));
			}
		}

		Tris.Reserve(GridN * GridN * 6);
		for (int32 iy = 0; iy < GridN; ++iy)
		{
			for (int32 ix = 0; ix < GridN; ++ix)
			{
				const int32 A = iy * (GridN + 1) + ix;
				const int32 B = A + 1;
				const int32 C = A + (GridN + 1);
				const int32 D = C + 1;
				Tris.Add(A); Tris.Add(C); Tris.Add(B);
				Tris.Add(B); Tris.Add(C); Tris.Add(D);
			}
		}

		PMC->CreateMeshSection(0, Verts, Tris, Normals, UVs, Colors, TArray<FProcMeshTangent>(), true);
		ApplyColorMat(PMC, FLinearColor(0.14f, 0.26f, 0.09f), World);
	}

	// Sandy coastal ring around the island
	if (AStaticMeshActor* Beach = World->SpawnActor<AStaticMeshActor>(FVector(0, 0, -18.0f), FRotator::ZeroRotator, SP))
	{
		if (UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")))
		{
			UStaticMeshComponent* MC = Beach->GetStaticMeshComponent();
			MC->SetStaticMesh(Cyl);
			MC->SetWorldScale3D(FVector(168.0f, 168.0f, 0.22f));
			MC->SetCastShadow(false);
			MC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			ApplyColorMat(MC, FLinearColor(0.68f, 0.60f, 0.42f), World);
		}
	}

	// 3. Town District at Z = 100cm (Paved Crossroads + 6 Enterable Buildings + Vehicles + Crates)
	SpawnBoxActor(World, FVector(0.0f, 0.0f, 102.0f), FVector(64.0f, 7.5f, 0.05f), FLinearColor(0.11f, 0.12f, 0.13f), false);
	SpawnBoxActor(World, FVector(0.0f, 0.0f, 102.5f), FVector(7.5f, 64.0f, 0.05f), FLinearColor(0.11f, 0.12f, 0.13f), false);
	for (int32 i = -28; i <= 28; i += 6)
	{
		if (FMath::Abs(i) < 5) continue;
		SpawnBoxActor(World, FVector(i * 100.0f, 0.0f, 105.0f), FVector(2.8f, 0.20f, 0.02f), FLinearColor(0.85f, 0.80f, 0.50f), false);
		SpawnBoxActor(World, FVector(0.0f, i * 100.0f, 105.0f), FVector(0.20f, 2.8f, 0.02f), FLinearColor(0.85f, 0.80f, 0.50f), false);
	}

	auto SpawnBuilding = [&](const FVector& Center, const FLinearColor& WallCol)
	{
		SpawnBoxActor(World, Center + FVector(0, 0, 106), FVector(7.6f, 7.6f, 0.12f), FLinearColor(0.25f, 0.25f, 0.26f), true);
		SpawnBoxActor(World, Center + FVector(0, 0, 420), FVector(8.0f, 8.0f, 0.22f), FLinearColor(0.22f, 0.22f, 0.24f), true);
		SpawnBoxActor(World, Center + FVector(-365, 0, 260), FVector(0.28f, 7.6f, 3.1f), WallCol, true);
		SpawnBoxActor(World, Center + FVector(0, -365, 260), FVector(7.6f, 0.28f, 3.1f), WallCol, true);
		SpawnBoxActor(World, Center + FVector(0, 365, 260), FVector(7.6f, 0.28f, 3.1f), WallCol, true);
		SpawnBoxActor(World, Center + FVector(365, -230, 260), FVector(0.28f, 3.0f, 3.1f), WallCol, true);
		SpawnBoxActor(World, Center + FVector(365, 230, 260), FVector(0.28f, 3.0f, 3.1f), WallCol, true);
	};

	SpawnBuilding(FVector(1100.0f, -1050.0f, 0.0f), FLinearColor(0.46f, 0.44f, 0.40f));
	SpawnBuilding(FVector(-1150.0f, 1050.0f, 0.0f), FLinearColor(0.42f, 0.45f, 0.48f));
	SpawnBuilding(FVector(1150.0f, 1050.0f, 0.0f), FLinearColor(0.50f, 0.42f, 0.36f));
	SpawnBuilding(FVector(-1150.0f, -1050.0f, 0.0f), FLinearColor(0.40f, 0.42f, 0.38f));
	SpawnBuilding(FVector(2150.0f, -950.0f, 0.0f), FLinearColor(0.44f, 0.44f, 0.44f));
	SpawnBuilding(FVector(-2150.0f, 950.0f, 0.0f), FLinearColor(0.48f, 0.43f, 0.38f));

	auto SpawnProp = [&](UStaticMesh* Mesh, const FVector& Loc, const FRotator& Rot, float TargetCm)
	{
		if (!Mesh) return;
		if (AStaticMeshActor* Prop = World->SpawnActor<AStaticMeshActor>(Loc, Rot, SP))
		{
			UStaticMeshComponent* MC = Prop->GetStaticMeshComponent();
			MC->SetMobility(EComponentMobility::Static);
			MC->SetStaticMesh(Mesh);
			MC->SetWorldScale3D(FVector(ComputeNormScale(Mesh, TargetCm)));
			MC->SetCastShadow(false);
			MC->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		}
	};

	UStaticMesh* CrateMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DropZoneAssets/Environment/SM_WoodenCrate.SM_WoodenCrate"));
	UStaticMesh* SuvMesh   = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DropZoneAssets/Environment/SM_SUV.SM_SUV"));
	UStaticMesh* TruckMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DropZoneAssets/Environment/SM_Truck.SM_Truck"));

	const FVector CrateSpots[] = {
		FVector(550, 500, 102), FVector(670, 500, 102), FVector(-580, -480, 102),
		FVector(1050, -1020, 112), FVector(-1100, 1020, 112)
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(CrateSpots); ++i)
	{
		SpawnProp(CrateMesh, CrateSpots[i], FRotator(0.0f, i * 25.0f, 0.0f), 115.0f);
	}
	SpawnProp(SuvMesh, FVector(780.0f, 220.0f, 102.0f), FRotator(0.0f, 15.0f, 0.0f), 420.0f);
	SpawnProp(TruckMesh, FVector(-220.0f, -920.0f, 102.0f), FRotator(0.0f, -85.0f, 0.0f), 480.0f);

	// 4. Instanced 60-FPS Vegetation & Rocks (HISM batches all trees into 1 draw call per mesh!)
	if (AActor* VegActor = World->SpawnActor<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, SP))
	{
		USceneComponent* VegRoot = NewObject<USceneComponent>(VegActor, TEXT("VegRoot"));
		VegRoot->RegisterComponent();
		VegActor->SetRootComponent(VegRoot);

		auto MakeHISM = [&](UStaticMesh* Mesh) -> UHierarchicalInstancedStaticMeshComponent*
		{
			if (!Mesh) return nullptr;
			UHierarchicalInstancedStaticMeshComponent* HISM = NewObject<UHierarchicalInstancedStaticMeshComponent>(VegActor);
			HISM->SetStaticMesh(Mesh);
			HISM->SetCastShadow(false);
			HISM->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			HISM->SetupAttachment(VegRoot);
			HISM->RegisterComponent();
			return HISM;
		};

		UStaticMesh* PineMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DropZoneAssets/Environment/SM_PineTree.SM_PineTree"));
		UStaticMesh* OakMesh  = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DropZoneAssets/Environment/SM_OakTree.SM_OakTree"));
		UStaticMesh* PalmMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DropZoneAssets/Environment/SM_PalmTree.SM_PalmTree"));
		UStaticMesh* RockMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DropZoneAssets/Environment/SM_IslandRock.SM_IslandRock"));

		UHierarchicalInstancedStaticMeshComponent* PineHISM = MakeHISM(PineMesh);
		UHierarchicalInstancedStaticMeshComponent* OakHISM  = MakeHISM(OakMesh);
		UHierarchicalInstancedStaticMeshComponent* PalmHISM = MakeHISM(PalmMesh);
		UHierarchicalInstancedStaticMeshComponent* RockHISM = MakeHISM(RockMesh);

		const float PineBase = ComputeNormScale(PineMesh, 680.0f);
		const float OakBase  = ComputeNormScale(OakMesh, 560.0f);
		const float PalmBase = ComputeNormScale(PalmMesh, 620.0f);
		const float RockBase = ComputeNormScale(RockMesh, 220.0f);

		FRandomStream Rng(1337);
		for (int32 i = 0; i < 125; ++i)
		{
			const float Ang = Rng.FRandRange(0.0f, 6.28318f);
			const float Dist = Rng.FRandRange(3350.0f, 7500.0f);
			const float X = FMath::Cos(Ang) * Dist;
			const float Y = FMath::Sin(Ang) * Dist;
			if (FMath::Abs(X) < 550.0f || FMath::Abs(Y) < 550.0f) continue; // keep roads clear
			const float Z = IslandHeightAt(X, Y) - 10.0f;
			if (Z < 10.0f) continue;

			const FRotator Rot(0.0f, Rng.FRandRange(0.0f, 360.0f), 0.0f);
			const float Var = Rng.FRandRange(0.85f, 1.25f);
			if (Dist > 6400.0f && PalmHISM)
			{
				PalmHISM->AddInstance(FTransform(Rot, FVector(X, Y, Z), FVector(PalmBase * Var)));
			}
			else if ((i % 2 == 0) && PineHISM)
			{
				PineHISM->AddInstance(FTransform(Rot, FVector(X, Y, Z), FVector(PineBase * Var)));
			}
			else if (OakHISM)
			{
				OakHISM->AddInstance(FTransform(Rot, FVector(X, Y, Z), FVector(OakBase * Var)));
			}
		}

		if (RockHISM)
		{
			for (int32 i = 0; i < 36; ++i)
			{
				const float Ang = Rng.FRandRange(0.0f, 6.28318f);
				const float Dist = Rng.FRandRange(2900.0f, 7200.0f);
				const float X = FMath::Cos(Ang) * Dist;
				const float Y = FMath::Sin(Ang) * Dist;
				if (FMath::Abs(X) < 550.0f || FMath::Abs(Y) < 550.0f) continue;
				const float Z = IslandHeightAt(X, Y) - 8.0f;
				RockHISM->AddInstance(FTransform(FRotator(0.0f, Rng.FRandRange(0.0f, 360.0f), 0.0f), FVector(X, Y, Z), FVector(RockBase * Rng.FRandRange(0.8f, 1.4f))));
			}
		}
	}
}

void UDropZoneWorldSubsystem::SetupPUBGHUDAndUI(UWorld* World)
{
	if (!World) return;
	UWidgetLayoutLibrary::RemoveAllWidgets(World);

	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		PC->ActivateTouchInterface(nullptr);
		PC->ClientSetHUD(ADropZoneHUD::StaticClass());
		if (APawn* P = PC->GetPawn())
		{
			if (P->GetActorLocation().Z < 120.0f)
			{
				P->SetActorLocation(FVector(0.0f, 0.0f, 220.0f));
			}
		}
	}
}

void UDropZoneWorldSubsystem::SpawnInitialLootAndTargets(UWorld* World)
{
	if (!World) return;
	const FLinearColor Gold(0.95f, 0.72f, 0.18f);
	const FLinearColor Amber(0.95f, 0.55f, 0.15f);
	const FLinearColor Cyan(0.20f, 0.78f, 0.95f);
	const FLinearColor Green(0.25f, 0.85f, 0.42f);

	// Weapons & Ammo on the town plateau (Z = 104cm)
	SpawnLootItem(World, FVector(280, -180, 104), EDropZoneLootType::Weapon, TEXT("m416"), TEXT("M416 (5.56mm)"), 1, Gold);
	SpawnLootItem(World, FVector(280, 180, 104), EDropZoneLootType::Weapon, TEXT("akm"), TEXT("AKM (7.62mm)"), 1, Gold);
	SpawnLootItem(World, FVector(520, 0, 104), EDropZoneLootType::Ammo, TEXT("556"), TEXT("5.56mm Ammo x90"), 90, Amber);
	SpawnLootItem(World, FVector(520, -240, 104), EDropZoneLootType::Ammo, TEXT("762"), TEXT("7.62mm Ammo x60"), 60, Amber);
	SpawnLootItem(World, FVector(-350, 320, 104), EDropZoneLootType::Weapon, TEXT("ump"), TEXT("UMP45 (.45/9mm)"), 1, Gold);
	SpawnLootItem(World, FVector(-350, -320, 104), EDropZoneLootType::Weapon, TEXT("k98"), TEXT("Kar98k (7.62mm)"), 1, Gold);
	SpawnLootItem(World, FVector(850, 420, 104), EDropZoneLootType::Weapon, TEXT("s1897"), TEXT("S1897 Shotgun"), 1, Gold);
	SpawnLootItem(World, FVector(420, 340, 104), EDropZoneLootType::Scope, TEXT("4"), TEXT("4x ACOG Scope"), 4, Cyan);
	SpawnLootItem(World, FVector(-420, 120, 104), EDropZoneLootType::Scope, TEXT("6"), TEXT("6x Sniper Scope"), 6, Cyan);
	SpawnLootItem(World, FVector(160, 420, 104), EDropZoneLootType::Helmet, TEXT("3"), TEXT("Spetsnaz Helmet Lv3"), 3, Green);
	SpawnLootItem(World, FVector(160, -420, 104), EDropZoneLootType::Vest, TEXT("3"), TEXT("Military Vest Lv3"), 3, Green);
	SpawnLootItem(World, FVector(650, -350, 104), EDropZoneLootType::Heal, TEXT("med"), TEXT("First Aid Kit"), 1, Green);
	SpawnLootItem(World, FVector(-650, -250, 104), EDropZoneLootType::Drink, TEXT("drink"), TEXT("Energy Drink"), 2, Cyan);

	// Combat Practice Targets
	const FVector TargetSpots[] = {
		FVector(1400, -420, 190), FVector(1650, 480, 190), FVector(-1400, -520, 190), FVector(0, 1800, 190)
	};
	for (const FVector& Pos : TargetSpots)
	{
		if (AStaticMeshActor* Tgt = SpawnBoxActor(World, Pos, FVector(0.8f, 0.8f, 1.8f), FLinearColor(0.85f, 0.20f, 0.16f), true))
		{
			Tgt->Tags.Add(TEXT("DropZoneTarget"));
		}
	}
}
