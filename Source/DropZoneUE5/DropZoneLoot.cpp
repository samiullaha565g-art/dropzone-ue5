#include "DropZoneLoot.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"

ADropZoneLoot::ADropZoneLoot()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	RingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RingMesh"));
	RingMesh->SetupAttachment(Root);
	RingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	BoxMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoxMesh"));
	BoxMesh->SetupAttachment(Root);
	BoxMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(Root);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")))
	{
		RingMesh->SetStaticMesh(Cyl);
		RingMesh->SetRelativeScale3D(FVector(0.85f, 0.85f, 0.03f));
		RingMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 3.0f));
	}
	if (UStaticMesh* Box = LoadObject<UStaticMesh>(nullptr, TEXT("/ALS/ALS/OverlayObjects/Box/SM_Als_Box.SM_Als_Box")))
	{
		BoxMesh->SetStaticMesh(Box);
		BoxMesh->SetRelativeScale3D(FVector(0.65f, 0.65f, 0.65f));
		BoxMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 18.0f));
	}
	else if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
	{
		BoxMesh->SetStaticMesh(Cube);
		BoxMesh->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.20f));
		BoxMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 14.0f));
	}
}

void ADropZoneLoot::InitLoot(const FDropZoneLootInfo& InInfo)
{
	LootInfo = InInfo;
	BaseZ = GetActorLocation().Z;
	Phase = FMath::FRandRange(0.0f, 6.28f);

	const bool bIsWeapon = (InInfo.Type == EDropZoneLootType::Weapon);
	BoxMesh->SetVisibility(true);
	WeaponMesh->SetVisibility(false);

	if (bIsWeapon)
	{
		FString AssetPath = TEXT("/Game/DropZoneAssets/Weapons/SM_M416.SM_M416");
		if (InInfo.SubId == TEXT("akm"))        AssetPath = TEXT("/Game/DropZoneAssets/Weapons/SM_AKM.SM_AKM");
		else if (InInfo.SubId == TEXT("ump"))   AssetPath = TEXT("/Game/DropZoneAssets/Weapons/SM_UMP45.SM_UMP45");
		else if (InInfo.SubId == TEXT("k98"))   AssetPath = TEXT("/Game/DropZoneAssets/Weapons/SM_K98k.SM_K98k");
		else if (InInfo.SubId == TEXT("s1897")) AssetPath = TEXT("/Game/DropZoneAssets/Weapons/SM_S1897.SM_S1897");

		if (UStaticMesh* RealGun = LoadObject<UStaticMesh>(nullptr, *AssetPath))
		{
			const FVector Size = RealGun->GetBounds().BoxExtent * 2.0f;
			const float MaxDim = FMath::Max3(Size.X, Size.Y, Size.Z);
			const float NormScale = 95.0f / FMath::Max(1.0f, MaxDim);

			BoxMesh->SetStaticMesh(RealGun);
			BoxMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 20.0f));
			BoxMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, 75.0f));
			BoxMesh->SetRelativeScale3D(FVector(NormScale));
			BoxMesh->SetCastShadow(false);
		}
		else
		{
			BoxMesh->SetVisibility(false);
			WeaponMesh->SetVisibility(true);
			USkeletalMesh* GunSk = LoadObject<USkeletalMesh>(nullptr, TEXT("/ALS/ALS/OverlayObjects/Rifle/SKM_Als_Rifle.SKM_Als_Rifle"));
			if (InInfo.SubId == TEXT("ump"))
			{
				if (USkeletalMesh* Smg = LoadObject<USkeletalMesh>(nullptr, TEXT("/ALS/ALS/OverlayObjects/Pistol/SKM_Als_Pistol.SKM_Als_Pistol")))
				{
					GunSk = Smg;
				}
			}
			if (GunSk)
			{
				WeaponMesh->SetSkeletalMesh(GunSk);
				WeaponMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 22.0f));
				WeaponMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, 75.0f));
				WeaponMesh->SetRelativeScale3D(FVector(1.25f));
			}
		}
	}
	else if (UStaticMesh* Crate = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DropZoneAssets/Environment/SM_WoodenCrate.SM_WoodenCrate")))
	{
		BoxMesh->SetStaticMesh(Crate);
		BoxMesh->SetRelativeScale3D(FVector(0.42f));
		BoxMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 16.0f));
	}

	if (UMaterial* BaseMat = LoadObject<UMaterial>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		UMaterialInstanceDynamic* RingMat = UMaterialInstanceDynamic::Create(BaseMat, this);
		if (RingMat)
		{
			RingMat->SetVectorParameterValue(TEXT("Color"), InInfo.Tint);
			RingMesh->SetMaterial(0, RingMat);
		}
		if (!bIsWeapon && !LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DropZoneAssets/Environment/SM_WoodenCrate.SM_WoodenCrate")))
		{
			UMaterialInstanceDynamic* BoxMat = UMaterialInstanceDynamic::Create(BaseMat, this);
			if (BoxMat)
			{
				BoxMat->SetVectorParameterValue(TEXT("Color"), InInfo.Tint * 0.75f);
				BoxMesh->SetMaterial(0, BoxMat);
			}
		}
	}
}

void ADropZoneLoot::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Phase += DeltaTime * 2.2f;
	const float Bob = FMath::Sin(Phase) * 4.0f;
	if (WeaponMesh && WeaponMesh->IsVisible())
	{
		WeaponMesh->AddLocalRotation(FRotator(0.0f, DeltaTime * 55.0f, 0.0f));
		WeaponMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 22.0f + Bob));
	}
	else if (BoxMesh && BoxMesh->IsVisible())
	{
		BoxMesh->AddLocalRotation(FRotator(0.0f, DeltaTime * 45.0f, 0.0f));
		BoxMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 16.0f + Bob));
	}
}
