#pragma once

#include "CoreMinimal.h"
#include "DropZoneTypes.generated.h"

UENUM(BlueprintType)
enum class EDropZoneLootType : uint8
{
	Weapon,
	Ammo,
	Scope,
	Helmet,
	Vest,
	Heal,
	Drink
};

USTRUCT(BlueprintType)
struct FDropZoneWeaponDef
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FString Id;
	UPROPERTY(BlueprintReadOnly) FString DisplayName;
	UPROPERTY(BlueprintReadOnly) FString AmmoType;
	UPROPERTY(BlueprintReadOnly) FString FireModeLabel = TEXT("AUTO");
	UPROPERTY(BlueprintReadOnly) int32 MagCap = 30;
	UPROPERTY(BlueprintReadOnly) float Rpm = 650.0f;
	UPROPERTY(BlueprintReadOnly) float Damage = 41.0f;
	UPROPERTY(BlueprintReadOnly) float HeadMult = 2.1f;
	UPROPERTY(BlueprintReadOnly) float MuzzleSpeedCm = 88000.0f;
	UPROPERTY(BlueprintReadOnly) float GravityScale = 1.0f;
	UPROPERTY(BlueprintReadOnly) float RecoilPitch = 0.45f;
	UPROPERTY(BlueprintReadOnly) float ReloadSec = 1.9f;
	UPROPERTY(BlueprintReadOnly) bool bAuto = true;
};

USTRUCT(BlueprintType)
struct FDropZoneWeaponSlot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite) bool bOccupied = false;
	UPROPERTY(BlueprintReadWrite) FString WeaponId;
	UPROPERTY(BlueprintReadWrite) int32 AmmoInMag = 0;
	UPROPERTY(BlueprintReadWrite) int32 ScopeZoom = 1; // 1, 2, 4, 6
};

USTRUCT(BlueprintType)
struct FDropZoneLootInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite) EDropZoneLootType Type = EDropZoneLootType::Ammo;
	UPROPERTY(BlueprintReadWrite) FString SubId;
	UPROPERTY(BlueprintReadWrite) FString DisplayName;
	UPROPERTY(BlueprintReadWrite) int32 Quantity = 1;
	UPROPERTY(BlueprintReadWrite) FLinearColor Tint = FLinearColor::Yellow;
};

struct FDropZoneWeaponCatalog
{
	static const TMap<FString, FDropZoneWeaponDef>& Get()
	{
		static TMap<FString, FDropZoneWeaponDef> Map;
		if (Map.Num() == 0)
		{
			{
				FDropZoneWeaponDef D;
				D.Id = TEXT("m416"); D.DisplayName = TEXT("M416"); D.AmmoType = TEXT("556");
				D.FireModeLabel = TEXT("AUTO"); D.MagCap = 30; D.Rpm = 680.0f;
				D.Damage = 41.0f; D.HeadMult = 2.1f; D.MuzzleSpeedCm = 88000.0f;
				D.RecoilPitch = 0.42f; D.ReloadSec = 1.9f; D.bAuto = true;
				Map.Add(D.Id, D);
			}
			{
				FDropZoneWeaponDef D;
				D.Id = TEXT("akm"); D.DisplayName = TEXT("AKM"); D.AmmoType = TEXT("762");
				D.FireModeLabel = TEXT("AUTO"); D.MagCap = 30; D.Rpm = 600.0f;
				D.Damage = 48.0f; D.HeadMult = 2.2f; D.MuzzleSpeedCm = 71500.0f;
				D.RecoilPitch = 0.62f; D.ReloadSec = 2.1f; D.bAuto = true;
				Map.Add(D.Id, D);
			}
			{
				FDropZoneWeaponDef D;
				D.Id = TEXT("ump"); D.DisplayName = TEXT("UMP45"); D.AmmoType = TEXT("9mm");
				D.FireModeLabel = TEXT("AUTO"); D.MagCap = 25; D.Rpm = 650.0f;
				D.Damage = 36.0f; D.HeadMult = 1.8f; D.MuzzleSpeedCm = 42000.0f;
				D.RecoilPitch = 0.28f; D.ReloadSec = 1.6f; D.bAuto = true;
				Map.Add(D.Id, D);
			}
			{
				FDropZoneWeaponDef D;
				D.Id = TEXT("k98"); D.DisplayName = TEXT("K98k"); D.AmmoType = TEXT("762");
				D.FireModeLabel = TEXT("BOLT"); D.MagCap = 5; D.Rpm = 42.0f;
				D.Damage = 95.0f; D.HeadMult = 2.6f; D.MuzzleSpeedCm = 96000.0f;
				D.RecoilPitch = 1.25f; D.ReloadSec = 2.4f; D.bAuto = false;
				Map.Add(D.Id, D);
			}
			{
				FDropZoneWeaponDef D;
				D.Id = TEXT("s1897"); D.DisplayName = TEXT("S1897"); D.AmmoType = TEXT("12G");
				D.FireModeLabel = TEXT("PUMP"); D.MagCap = 5; D.Rpm = 72.0f;
				D.Damage = 110.0f; D.HeadMult = 1.5f; D.MuzzleSpeedCm = 38000.0f;
				D.RecoilPitch = 1.45f; D.ReloadSec = 2.2f; D.bAuto = false;
				Map.Add(D.Id, D);
			}
		}
		return Map;
	}
};
