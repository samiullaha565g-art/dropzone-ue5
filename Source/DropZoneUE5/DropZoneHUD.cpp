#include "DropZoneHUD.h"
#include "DropZoneCombatFX.h"
#include "DropZoneLoot.h"
#include "AlsCharacter.h"
#include "Utility/AlsGameplayTags.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Widgets/SLeafWidget.h"

class SDropZoneTouchLayer : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SDropZoneTouchLayer) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ADropZoneHUD>, OwnerHUD)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		OwnerHUD = InArgs._OwnerHUD;
		SetVisibility(EVisibility::Visible);
	}

	virtual bool SupportsKeyboardFocus() const override { return false; }

	virtual FVector2D ComputeDesiredSize(float) const override
	{
		return FVector2D(1280.0f, 720.0f);
	}

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override
	{
		return LayerId;
	}

	virtual FReply OnTouchStarted(const FGeometry& MyGeometry, const FPointerEvent& InTouchEvent) override
	{
		if (OwnerHUD.IsValid())
		{
			OwnerHUD->OnTouchDown(InTouchEvent.GetPointerIndex(), ToNormPos(MyGeometry, InTouchEvent.GetScreenSpacePosition()));
			return FReply::Handled();
		}
		return FReply::Unhandled();
	}

	virtual FReply OnTouchMoved(const FGeometry& MyGeometry, const FPointerEvent& InTouchEvent) override
	{
		if (OwnerHUD.IsValid())
		{
			OwnerHUD->OnTouchMove(InTouchEvent.GetPointerIndex(), ToNormPos(MyGeometry, InTouchEvent.GetScreenSpacePosition()));
			return FReply::Handled();
		}
		return FReply::Unhandled();
	}

	virtual FReply OnTouchEnded(const FGeometry& MyGeometry, const FPointerEvent& InTouchEvent) override
	{
		if (OwnerHUD.IsValid())
		{
			OwnerHUD->OnTouchUp(InTouchEvent.GetPointerIndex(), ToNormPos(MyGeometry, InTouchEvent.GetScreenSpacePosition()));
			return FReply::Handled();
		}
		return FReply::Unhandled();
	}

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (!MouseEvent.IsTouchEvent() && OwnerHUD.IsValid())
		{
			OwnerHUD->OnTouchDown(99, ToNormPos(MyGeometry, MouseEvent.GetScreenSpacePosition()));
			return FReply::Handled().CaptureMouse(SharedThis(this));
		}
		return FReply::Unhandled();
	}

	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (!MouseEvent.IsTouchEvent() && HasMouseCapture() && OwnerHUD.IsValid())
		{
			OwnerHUD->OnTouchMove(99, ToNormPos(MyGeometry, MouseEvent.GetScreenSpacePosition()));
			return FReply::Handled();
		}
		return FReply::Unhandled();
	}

	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (!MouseEvent.IsTouchEvent() && HasMouseCapture() && OwnerHUD.IsValid())
		{
			OwnerHUD->OnTouchUp(99, ToNormPos(MyGeometry, MouseEvent.GetScreenSpacePosition()));
			return FReply::Handled().ReleaseMouseCapture();
		}
		return FReply::Unhandled();
	}

private:
	FVector2D ToNormPos(const FGeometry& MyGeometry, const FVector2D& ScreenPos) const
	{
		const FVector2D Local = MyGeometry.AbsoluteToLocal(ScreenPos);
		const FVector2D Size = MyGeometry.GetLocalSize();
		if (Size.X > 1.0f && Size.Y > 1.0f)
		{
			return FVector2D(FMath::Clamp(Local.X / Size.X, 0.0f, 1.0f), FMath::Clamp(Local.Y / Size.Y, 0.0f, 1.0f));
		}
		return FVector2D(0.5f, 0.5f);
	}

	TWeakObjectPtr<ADropZoneHUD> OwnerHUD;
};

void ADropZoneHUD::BeginPlay()
{
	Super::BeginPlay();

	WeaponSlots.SetNum(2);
	WeaponSlots[0].bOccupied = true;
	WeaponSlots[0].WeaponId = TEXT("m416");
	WeaponSlots[0].AmmoInMag = 30;
	WeaponSlots[0].ScopeZoom = 1;

	WeaponSlots[1].bOccupied = false;
	ActiveSlot = 0;

	AmmoReserve.Add(TEXT("556"), 120);
	AmmoReserve.Add(TEXT("762"), 60);
	AmmoReserve.Add(TEXT("9mm"), 90);
	AmmoReserve.Add(TEXT("12G"), 20);

	if (AAlsCharacter* Als = GetAlsChar())
	{
		Als->SetOverlayMode(AlsOverlayModeTags::Rifle);
	}

	if (GEngine && GEngine->GameViewport)
	{
		TouchLayer = SNew(SDropZoneTouchLayer).OwnerHUD(this);
		GEngine->GameViewport->AddViewportWidgetContent(TouchLayer.ToSharedRef(), 100);
	}

	PushFeed(TEXT("Drop Zone UE5 + ALS-Refactored Ready!"), FLinearColor(0.25f, 0.90f, 0.45f));
}

void ADropZoneHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (TouchLayer.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(TouchLayer.ToSharedRef());
		TouchLayer.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

AAlsCharacter* ADropZoneHUD::GetAlsChar() const
{
	if (APlayerController* PC = GetOwningPlayerController())
	{
		return Cast<AAlsCharacter>(PC->GetPawn());
	}
	return nullptr;
}

void ADropZoneHUD::PushFeed(const FString& Msg, const FLinearColor& Col)
{
	Feed.Insert({Msg, Col, 4.0f}, 0);
	if (Feed.Num() > 4) Feed.SetNum(4);
}

void ADropZoneHUD::SelectWeaponSlot(int32 SlotIdx)
{
	if (SlotIdx < 0 || SlotIdx > 1) return;
	if (!WeaponSlots[SlotIdx].bOccupied) return;
	ActiveSlot = SlotIdx;
	ReloadTimer = 0.0f;
	if (AAlsCharacter* Als = GetAlsChar())
	{
		const FString& WId = WeaponSlots[ActiveSlot].WeaponId;
		Als->SetOverlayMode(WId == TEXT("ump") ? AlsOverlayModeTags::PistolTwoHanded : AlsOverlayModeTags::Rifle);
	}
}

void ADropZoneHUD::CycleScope()
{
	if (!WeaponSlots[ActiveSlot].bOccupied) return;
	int32& Z = WeaponSlots[ActiveSlot].ScopeZoom;
	Z = (Z == 1) ? 2 : ((Z == 2) ? 4 : ((Z == 4) ? 6 : 1));
}

void ADropZoneHUD::StartReload()
{
	if (!WeaponSlots[ActiveSlot].bOccupied || ReloadTimer > 0.0f) return;
	const FDropZoneWeaponDef* Def = FDropZoneWeaponCatalog::Get().Find(WeaponSlots[ActiveSlot].WeaponId);
	if (!Def) return;
	const int32 Res = AmmoReserve.FindRef(Def->AmmoType);
	if (WeaponSlots[ActiveSlot].AmmoInMag >= Def->MagCap || Res <= 0) return;
	ReloadDuration = Def->ReloadSec;
	ReloadTimer = ReloadDuration;
	FDropZoneAudio::PlayReload(this);
	PushFeed(FString::Printf(TEXT("Reloading %s..."), *Def->DisplayName), FLinearColor(0.95f, 0.78f, 0.25f));
}

void ADropZoneHUD::NotifyTargetHit(bool bHeadshot)
{
	HitmarkerTimer = 0.22f;
	bLastHitHead = bHeadshot;
	Kills++;
	FDropZoneAudio::PlayHitmarker(this, bHeadshot);
	PushFeed(bHeadshot ? TEXT("Target Hit (HEADSHOT)!") : TEXT("Target Eliminated!"), FLinearColor(0.95f, 0.30f, 0.25f));
}

void ADropZoneHUD::UseFirstAid()
{
	if (FirstAidCount <= 0 || Health >= 99.0f) return;
	FirstAidCount--;
	Health = FMath::Min(100.0f, Health + 55.0f);
	PushFeed(TEXT("Used First Aid (+55 HP)"), FLinearColor(0.30f, 0.90f, 0.45f));
}

void ADropZoneHUD::UseEnergyDrink()
{
	if (DrinkCount <= 0) return;
	DrinkCount--;
	Boost = FMath::Min(100.0f, Boost + 45.0f);
	PushFeed(TEXT("Energy Drink (+45 Boost)"), FLinearColor(0.25f, 0.80f, 0.98f));
}

void ADropZoneHUD::ToggleBag()
{
	bBagOpen = !bBagOpen;
}

void ADropZoneHUD::PickupLootActor(ADropZoneLoot* LootActor)
{
	if (!LootActor) return;
	const FDropZoneLootInfo& Info = LootActor->LootInfo;

	if (Info.Type == EDropZoneLootType::Weapon)
	{
		const FDropZoneWeaponDef* Def = FDropZoneWeaponCatalog::Get().Find(Info.SubId);
		const int32 Mag = Def ? Def->MagCap : 30;
		int32 Target = !WeaponSlots[0].bOccupied ? 0 : (!WeaponSlots[1].bOccupied ? 1 : ActiveSlot);
		WeaponSlots[Target].bOccupied = true;
		WeaponSlots[Target].WeaponId = Info.SubId;
		WeaponSlots[Target].AmmoInMag = Mag;
		WeaponSlots[Target].ScopeZoom = 1;
		SelectWeaponSlot(Target);
		if (Def)
		{
			AmmoReserve.FindOrAdd(Def->AmmoType) += Mag;
		}
		PushFeed(FString::Printf(TEXT("Equipped %s"), *Info.DisplayName), FLinearColor(0.95f, 0.75f, 0.20f));
	}
	else if (Info.Type == EDropZoneLootType::Ammo)
	{
		AmmoReserve.FindOrAdd(Info.SubId) += Info.Quantity;
		PushFeed(FString::Printf(TEXT("+%d %s"), Info.Quantity, *Info.DisplayName), FLinearColor(0.95f, 0.65f, 0.20f));
	}
	else if (Info.Type == EDropZoneLootType::Scope)
	{
		if (WeaponSlots[ActiveSlot].bOccupied)
		{
			WeaponSlots[ActiveSlot].ScopeZoom = Info.Quantity;
		}
		PushFeed(FString::Printf(TEXT("Attached %s"), *Info.DisplayName), FLinearColor(0.25f, 0.85f, 0.98f));
	}
	else if (Info.Type == EDropZoneLootType::Helmet)
	{
		HelmetLv = FMath::Max(HelmetLv, Info.Quantity);
		PushFeed(FString::Printf(TEXT("Helmet Lv%d"), HelmetLv), FLinearColor(0.30f, 0.90f, 0.45f));
	}
	else if (Info.Type == EDropZoneLootType::Vest)
	{
		VestLv = FMath::Max(VestLv, Info.Quantity);
		PushFeed(FString::Printf(TEXT("Vest Lv%d"), VestLv), FLinearColor(0.30f, 0.90f, 0.45f));
	}
	else if (Info.Type == EDropZoneLootType::Heal)
	{
		FirstAidCount += Info.Quantity;
		PushFeed(TEXT("+First Aid Kit"), FLinearColor(0.30f, 0.90f, 0.45f));
	}
	else if (Info.Type == EDropZoneLootType::Drink)
	{
		DrinkCount += Info.Quantity;
		PushFeed(TEXT("+Energy Drink"), FLinearColor(0.25f, 0.85f, 0.98f));
	}

	LootActor->Destroy();
}

void ADropZoneHUD::FireActiveWeapon()
{
	if (!WeaponSlots[ActiveSlot].bOccupied || ReloadTimer > 0.0f) return;
	const FDropZoneWeaponDef* Def = FDropZoneWeaponCatalog::Get().Find(WeaponSlots[ActiveSlot].WeaponId);
	if (!Def) return;
	if (!Def->bAuto && !bSemiReleased) return;
	if (WeaponSlots[ActiveSlot].AmmoInMag <= 0)
	{
		StartReload();
		return;
	}
	if (!Def->bAuto) bSemiReleased = false;

	WeaponSlots[ActiveSlot].AmmoInMag--;
	FireCooldown = 60.0f / FMath::Max(1.0f, Def->Rpm);

	APlayerController* PC = GetOwningPlayerController();
	AAlsCharacter* Als = GetAlsChar();
	UWorld* World = GetWorld();
	if (!PC || !World) return;

	FVector CamLoc;
	FRotator CamRot;
	PC->GetPlayerViewPoint(CamLoc, CamRot);

	// Recoil kick (matches non-inverted AddPitchInput)
	PC->AddPitchInput(Def->RecoilPitch * 0.45f);
	PC->AddYawInput(FMath::FRandRange(-0.18f, 0.18f) * Def->RecoilPitch);
	RecoilPitchAccum = FMath::Min(8.0f, RecoilPitchAccum + Def->RecoilPitch);

	// Aim point from camera crosshair (ignore player pawn & attached weapon actors)
	const FVector AimTraceStart = CamLoc + CamRot.Vector() * 140.0f;
	const FVector AimTraceEnd = CamLoc + CamRot.Vector() * 25000.0f;
	FVector AimPoint = AimTraceEnd;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PUBGBullet), true);
	if (Als)
	{
		Params.AddIgnoredActor(Als);
		TArray<AActor*> AttachedActors;
		Als->GetAttachedActors(AttachedActors, false, true);
		Params.AddIgnoredActors(AttachedActors);
	}
	FHitResult AimHit;
	if (World->LineTraceSingleByChannel(AimHit, AimTraceStart, AimTraceEnd, ECC_Visibility, Params))
	{
		AimPoint = AimHit.ImpactPoint;
	}

	// Use ALS character's own attached overlay weapon mesh muzzle if present
	FVector MuzzlePos = CamLoc + CamRot.Vector() * 180.0f;
	if (Als && Als->GetMesh())
	{
		TArray<USceneComponent*> Attached;
		Als->GetMesh()->GetChildrenComponents(true, Attached);
		for (USceneComponent* Comp : Attached)
		{
			if (UMeshComponent* WpnMesh = Cast<UMeshComponent>(Comp))
			{
				if (WpnMesh != Als->GetMesh() && WpnMesh->IsVisible())
				{
					MuzzlePos = WpnMesh->DoesSocketExist(TEXT("Muzzle"))
						? WpnMesh->GetSocketLocation(TEXT("Muzzle"))
						: (WpnMesh->GetComponentLocation() + CamRot.Vector() * 55.0f);
					break;
				}
			}
		}
	}

	const FVector FireDir = (AimPoint - MuzzlePos).GetSafeNormal();
	const FRotator FireRot = FireDir.Rotation();

	// 1. Gunshot Audio
	FDropZoneAudio::PlayGunshot(this, Def->Id);

	// 2. Muzzle Flash + Smoke VFX
	ADropZoneVfxBurst::SpawnMuzzleFlash(World, MuzzlePos, FireRot);

	// 3. Real Parabolic Bullet Projectiles (6 pellets for shotgun, 1 for others)
	const int32 Pellets = (Def->Id == TEXT("s1897")) ? 6 : 1;
	const float SpreadDeg = (Def->Id == TEXT("s1897")) ? 3.2f : (bAdsHeld ? 0.15f : 0.75f);
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (int32 p = 0; p < Pellets; ++p)
	{
		const FVector Dir = FMath::VRandCone(FireDir, FMath::DegreesToRadians(SpreadDeg));
		if (ADropZoneBullet* Bullet = World->SpawnActor<ADropZoneBullet>(MuzzlePos, Dir.Rotation(), SP))
		{
			Bullet->InitBullet(MuzzlePos, Dir * Def->MuzzleSpeedCm, Def->GravityScale, Als, this);
		}
	}
}

void ADropZoneHUD::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (DeltaSeconds > 0.0001f)
	{
		SmoothedFps = FMath::Lerp(SmoothedFps, 1.0f / DeltaSeconds, 0.1f);
	}
	UpdateMovementAndTimers(DeltaSeconds);
}

void ADropZoneHUD::UpdateMovementAndTimers(float DeltaSeconds)
{
	APlayerController* PC = GetOwningPlayerController();
	AAlsCharacter* Als = GetAlsChar();
	if (!PC || !Als) return;

	// Customize ALS Soldier once (Olive Tactical Uniform + Charcoal Armor + Fitted Helmet & Backpack)
	if (!bSoldierCustomized && Als->GetMesh())
	{
		bSoldierCustomized = true;
		UMaterial* BaseMat = LoadObject<UMaterial>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		if (BaseMat)
		{
			if (UMaterialInstanceDynamic* BodyMat = UMaterialInstanceDynamic::Create(BaseMat, Als))
			{
				BodyMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.16f, 0.21f, 0.13f));
				Als->GetMesh()->SetMaterial(0, BodyMat);
			}
			if (Als->GetMesh()->GetNumMaterials() > 1)
			{
				if (UMaterialInstanceDynamic* ArmorMat = UMaterialInstanceDynamic::Create(BaseMat, Als))
				{
					ArmorMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.09f, 0.10f, 0.11f));
					Als->GetMesh()->SetMaterial(1, ArmorMat);
				}
			}
		}
		if (UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
		{
			UStaticMeshComponent* Helmet = NewObject<UStaticMeshComponent>(Als);
			Helmet->SetStaticMesh(Sphere);
			Helmet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Helmet->SetCastShadow(false);
			if (BaseMat)
			{
				if (UMaterialInstanceDynamic* HMat = UMaterialInstanceDynamic::Create(BaseMat, Als))
				{
					HMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.12f, 0.15f, 0.10f));
					Helmet->SetMaterial(0, HMat);
				}
			}
			Helmet->RegisterComponent();
			Helmet->AttachToComponent(Als->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("head"));
			Helmet->SetRelativeLocation(FVector(0.0f, 0.0f, 9.0f));
			Helmet->SetRelativeScale3D(FVector(0.14f, 0.13f, 0.10f));
		}
		if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
		{
			UStaticMeshComponent* Pack = NewObject<UStaticMeshComponent>(Als);
			Pack->SetStaticMesh(Cube);
			Pack->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Pack->SetCastShadow(false);
			if (BaseMat)
			{
				if (UMaterialInstanceDynamic* PMat = UMaterialInstanceDynamic::Create(BaseMat, Als))
				{
					PMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.28f, 0.23f, 0.15f));
					Pack->SetMaterial(0, PMat);
				}
			}
			Pack->RegisterComponent();
			Pack->AttachToComponent(Als->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("spine_03"));
			Pack->SetRelativeLocation(FVector(-14.0f, 0.0f, 2.0f));
			Pack->SetRelativeScale3D(FVector(0.11f, 0.16f, 0.22f));
		}
	}

	// Ensure ALS built-in weapon overlay stays synced with equipped slot
	const FString ActiveWId = WeaponSlots[ActiveSlot].bOccupied ? WeaponSlots[ActiveSlot].WeaponId : FString();
	const FGameplayTag DesiredOverlay = ActiveWId.IsEmpty()
		? AlsOverlayModeTags::Default
		: (ActiveWId == TEXT("ump") ? AlsOverlayModeTags::PistolTwoHanded : AlsOverlayModeTags::Rifle);
	if (Als->GetOverlayMode() != DesiredOverlay)
	{
		Als->SetOverlayMode(DesiredOverlay);
	}

	// Attach real 3D gun mesh to ALS hand_r socket with normalized real-world scale
	if (ActiveWId != LastEquippedWeaponId && Als->GetMesh())
	{
		LastEquippedWeaponId = ActiveWId;
		if (!EquippedGunMesh)
		{
			EquippedGunMesh = NewObject<UStaticMeshComponent>(Als, TEXT("DropZoneEquippedGun"));
			EquippedGunMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			EquippedGunMesh->SetCastShadow(false);
			EquippedGunMesh->RegisterComponent();
			EquippedGunMesh->AttachToComponent(Als->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("hand_r"));
			EquippedGunMesh->SetRelativeLocation(FVector(2.0f, 4.0f, 1.0f));
			EquippedGunMesh->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
		}

		FString GunPath;
		float TargetLen = 82.0f;
		if (ActiveWId == TEXT("m416"))       { GunPath = TEXT("/Game/DropZoneAssets/Weapons/SM_M416.SM_M416"); TargetLen = 82.0f; }
		else if (ActiveWId == TEXT("akm"))   { GunPath = TEXT("/Game/DropZoneAssets/Weapons/SM_AKM.SM_AKM"); TargetLen = 85.0f; }
		else if (ActiveWId == TEXT("ump"))   { GunPath = TEXT("/Game/DropZoneAssets/Weapons/SM_UMP45.SM_UMP45"); TargetLen = 58.0f; }
		else if (ActiveWId == TEXT("k98"))   { GunPath = TEXT("/Game/DropZoneAssets/Weapons/SM_K98k.SM_K98k"); TargetLen = 96.0f; }
		else if (ActiveWId == TEXT("s1897")) { GunPath = TEXT("/Game/DropZoneAssets/Weapons/SM_S1897.SM_S1897"); TargetLen = 90.0f; }

		UStaticMesh* RealGun = GunPath.IsEmpty() ? nullptr : LoadObject<UStaticMesh>(nullptr, *GunPath);
		EquippedGunMesh->SetStaticMesh(RealGun);
		EquippedGunMesh->SetVisibility(RealGun != nullptr);

		if (RealGun != nullptr)
		{
			const FVector Size = RealGun->GetBounds().BoxExtent * 2.0f;
			const float MaxDim = FMath::Max3(Size.X, Size.Y, Size.Z);
			const float NormScale = TargetLen / FMath::Max(1.0f, MaxDim);
			EquippedGunMesh->SetRelativeScale3D(FVector(NormScale));

			TArray<USceneComponent*> Attached;
			Als->GetMesh()->GetChildrenComponents(true, Attached);
			for (USceneComponent* Comp : Attached)
			{
				if (USkeletalMeshComponent* Sk = Cast<USkeletalMeshComponent>(Comp))
				{
					if (Sk != Als->GetMesh()) Sk->SetVisibility(false);
				}
			}
		}
	}

	// Move ALS character from virtual joystick + auto-run
	FVector2D MoveInp = JoyVec;
	if (bAutoRun && JoyFinger < 0) MoveInp = FVector2D(0.0f, -1.0f);

	const bool bHasMove = MoveInp.SizeSquared() > 0.02f;
	if (bHasMove)
	{
		const FRotator YawRot(0.0f, PC->GetControlRotation().Yaw, 0.0f);
		const FVector Fwd = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
		const FVector Right = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
		Als->AddMovementInput(Fwd, -MoveInp.Y);
		Als->AddMovementInput(Right, MoveInp.X);
	}

	const bool bWantSprint = bHasMove && (MoveInp.Y < -0.70f) && !bAdsHeld && !bFireHeld && Als->GetStance() != AlsStanceTags::Crouching;
	Als->SetDesiredGait(bWantSprint ? AlsGaitTags::Sprinting : (bHasMove ? AlsGaitTags::Running : AlsGaitTags::Walking));
	const bool bAimingNow = (bAdsHeld || bFireHeld) && ReloadTimer <= 0.0f;
	Als->SetDesiredAiming(bAimingNow);
	Als->SetDesiredRotationMode(bAimingNow ? AlsRotationModeTags::Aiming : AlsRotationModeTags::VelocityDirection);

	// Footstep audio cadence
	if (bHasMove && Als->GetCharacterMovement() && Als->GetCharacterMovement()->IsMovingOnGround())
	{
		FootstepTimer -= DeltaSeconds;
		if (FootstepTimer <= 0.0f)
		{
			FootstepTimer = bWantSprint ? 0.28f : 0.42f;
			const FVector Loc = Als->GetActorLocation();
			const bool bOnRoad = (FMath::Abs(Loc.X) < 460.0f || FMath::Abs(Loc.Y) < 460.0f);
			FDropZoneAudio::PlayFootstep(this, bOnRoad);
		}
	}
	else
	{
		FootstepTimer = 0.05f;
	}

	// Scope FOV zoom
	int32 Zoom = WeaponSlots[ActiveSlot].bOccupied ? WeaponSlots[ActiveSlot].ScopeZoom : 1;
	TargetFov = bAdsHeld ? (Zoom == 6 ? 18.0f : (Zoom == 4 ? 26.0f : (Zoom == 2 ? 44.0f : 62.0f))) : (bWantSprint ? 86.0f : 80.0f);
	CurrentFov = FMath::Lerp(CurrentFov, TargetFov, FMath::Clamp(DeltaSeconds * 12.0f, 0.0f, 1.0f));
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->SetFOV(CurrentFov);
	}

	// Timers
	FireCooldown = FMath::Max(0.0f, FireCooldown - DeltaSeconds);
	HitmarkerTimer = FMath::Max(0.0f, HitmarkerTimer - DeltaSeconds);
	RecoilPitchAccum = FMath::Max(0.0f, RecoilPitchAccum - DeltaSeconds * 8.0f);

	if (ReloadTimer > 0.0f)
	{
		ReloadTimer -= DeltaSeconds;
		if (ReloadTimer <= 0.0f && WeaponSlots[ActiveSlot].bOccupied)
		{
			if (const FDropZoneWeaponDef* Def = FDropZoneWeaponCatalog::Get().Find(WeaponSlots[ActiveSlot].WeaponId))
			{
				int32& Res = AmmoReserve.FindOrAdd(Def->AmmoType);
				const int32 Need = Def->MagCap - WeaponSlots[ActiveSlot].AmmoInMag;
				const int32 Take = FMath::Min(Need, Res);
				WeaponSlots[ActiveSlot].AmmoInMag += Take;
				Res -= Take;
			}
		}
	}

	if (bFireHeld && FireCooldown <= 0.0f && !bBagOpen)
	{
		FireActiveWeapon();
	}

	if (Boost > 0.0f)
	{
		Boost = FMath::Max(0.0f, Boost - DeltaSeconds * 1.5f);
		Health = FMath::Min(100.0f, Health + DeltaSeconds * 2.0f);
	}

	for (int32 i = Feed.Num() - 1; i >= 0; --i)
	{
		Feed[i].TimeLeft -= DeltaSeconds;
		if (Feed[i].TimeLeft <= 0.0f) Feed.RemoveAt(i);
	}

	// Scan nearby world loot (within 2.6m)
	NearbyLoot.Reset();
	TArray<AActor*> LootActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ADropZoneLoot::StaticClass(), LootActors);
	const FVector PLoc = Als->GetActorLocation();
	for (AActor* A : LootActors)
	{
		if (ADropZoneLoot* L = Cast<ADropZoneLoot>(A))
		{
			if (FVector::DistSquared(PLoc, L->GetActorLocation()) <= 260.0f * 260.0f)
			{
				NearbyLoot.Add(L);
			}
		}
	}
}

bool ADropZoneHUD::OnTouchDown(int32 FingerId, const FVector2D& NormPos)
{
	const FVector2D P(NormPos.X * CanvasW, NormPos.Y * CanvasH);

	// 1. Bag overlay taps
	if (bBagOpen)
	{
		// Close button top-right of bag
		if (P.X > CanvasW * 0.80f && P.Y < CanvasH * 0.22f)
		{
			ToggleBag();
			return true;
		}
		// Ground loot column (left)
		if (P.X > CanvasW * 0.08f && P.X < CanvasW * 0.34f && P.Y > CanvasH * 0.22f)
		{
			const int32 Idx = FMath::FloorToInt((P.Y - CanvasH * 0.22f) / 42.0f);
			if (NearbyLoot.IsValidIndex(Idx) && NearbyLoot[Idx].IsValid())
			{
				PickupLootActor(NearbyLoot[Idx].Get());
			}
			return true;
		}
		// Center column: tap First Aid / Drink
		if (P.X >= CanvasW * 0.36f && P.X <= CanvasW * 0.64f)
		{
			if (P.Y > CanvasH * 0.56f && P.Y < CanvasH * 0.66f) { UseFirstAid(); return true; }
			if (P.Y >= CanvasH * 0.66f && P.Y < CanvasH * 0.76f) { UseEnergyDrink(); return true; }
		}
		// Right column: tap Slot 1 / Slot 2
		if (P.X > CanvasW * 0.66f && P.X < CanvasW * 0.92f)
		{
			if (P.Y > CanvasH * 0.22f && P.Y < CanvasH * 0.44f) { SelectWeaponSlot(0); return true; }
			if (P.Y >= CanvasH * 0.46f && P.Y < CanvasH * 0.68f) { SelectWeaponSlot(1); return true; }
		}
		return true;
	}

	// 2. Nearby loot tray tap (above bottom weapon bar)
	if (NearbyLoot.Num() > 0 && P.X > CanvasW * 0.02f && P.X < CanvasW * 0.25f && P.Y > CanvasH * 0.22f && P.Y < CanvasH * 0.56f)
	{
		const int32 Idx = FMath::FloorToInt((P.Y - CanvasH * 0.25f) / 38.0f);
		if (NearbyLoot.IsValidIndex(Idx) && NearbyLoot[Idx].IsValid())
		{
			PickupLootActor(NearbyLoot[Idx].Get());
			return true;
		}
	}

	// 3. HUD Buttons hit-test
	for (const FDropZoneButtonRect& B : Buttons)
	{
		const bool bHit = B.bRect
			? (FMath::Abs(P.X - B.Center.X) <= B.HalfSize.X && FMath::Abs(P.Y - B.Center.Y) <= B.HalfSize.Y)
			: (FVector2D::Distance(P, B.Center) <= B.Radius * 1.15f);
		if (!bHit) continue;

		if (B.Id == TEXT("fire_r"))
		{
			FireFinger = FingerId; FireLast = P; bFireHeld = true; return true;
		}
		if (B.Id == TEXT("fire_l"))
		{
			FireLeftFinger = FingerId; bFireHeld = true; return true;
		}
		if (B.Id == TEXT("ads")) { bAdsHeld = !bAdsHeld; return true; }
		if (B.Id == TEXT("scope")) { CycleScope(); return true; }
		if (B.Id == TEXT("jmp")) { if (AAlsCharacter* Als = GetAlsChar()) Als->Jump(); return true; }
		if (B.Id == TEXT("crh"))
		{
			if (AAlsCharacter* Als = GetAlsChar())
			{
				Als->SetDesiredStance(Als->GetStance() == AlsStanceTags::Crouching ? AlsStanceTags::Standing : AlsStanceTags::Crouching);
			}
			return true;
		}
		if (B.Id == TEXT("prn"))
		{
			if (AAlsCharacter* Als = GetAlsChar()) Als->StartRollingGrounded(1.1f);
			return true;
		}
		if (B.Id == TEXT("rld")) { StartReload(); return true; }
		if (B.Id == TEXT("bag")) { ToggleBag(); return true; }
		if (B.Id == TEXT("heal")) { UseFirstAid(); return true; }
		if (B.Id == TEXT("drink")) { UseEnergyDrink(); return true; }
		if (B.Id == TEXT("slot0")) { SelectWeaponSlot(0); return true; }
		if (B.Id == TEXT("slot1")) { SelectWeaponSlot(1); return true; }
	}

	// 4. Left half = Floating Virtual Joystick; Right half = Camera Aim Look
	if (P.X < CanvasW * 0.45f && JoyFinger < 0)
	{
		JoyFinger = FingerId;
		JoyOrigin = P;
		JoyCurrent = P;
		JoyVec = FVector2D::ZeroVector;
		bAutoRun = false;
		return true;
	}
	if (P.X >= CanvasW * 0.45f && LookFinger < 0)
	{
		LookFinger = FingerId;
		LookLast = P;
		return true;
	}
	return false;
}

bool ADropZoneHUD::OnTouchMove(int32 FingerId, const FVector2D& NormPos)
{
	const FVector2D P(NormPos.X * CanvasW, NormPos.Y * CanvasH);

	if (FingerId == JoyFinger)
	{
		JoyCurrent = P;
		FVector2D D = P - JoyOrigin;
		const float MaxR = 62.0f;
		if (D.Size() > MaxR) D = D.GetSafeNormal() * MaxR;
		JoyVec = D / MaxR;
		if (P.Y < JoyOrigin.Y - 125.0f) bAutoRun = true;
		return true;
	}
	if (FingerId == LookFinger || FingerId == FireFinger)
	{
		FVector2D& Last = (FingerId == LookFinger) ? LookLast : FireLast;
		const FVector2D Delta = P - Last;
		Last = P;
		if (APlayerController* PC = GetOwningPlayerController())
		{
			const float Sens = bAdsHeld ? 0.14f : 0.24f;
			PC->AddYawInput(Delta.X * Sens);
			PC->AddPitchInput(-Delta.Y * Sens);
		}
		return true;
	}
	return false;
}

bool ADropZoneHUD::OnTouchUp(int32 FingerId, const FVector2D& NormPos)
{
	if (FingerId == JoyFinger)
	{
		JoyFinger = -1;
		JoyVec = FVector2D::ZeroVector;
		return true;
	}
	if (FingerId == LookFinger)
	{
		LookFinger = -1;
		return true;
	}
	if (FingerId == FireFinger)
	{
		FireFinger = -1;
		bFireHeld = (FireLeftFinger >= 0);
		if (!bFireHeld) bSemiReleased = true;
		return true;
	}
	if (FingerId == FireLeftFinger)
	{
		FireLeftFinger = -1;
		bFireHeld = (FireFinger >= 0);
		if (!bFireHeld) bSemiReleased = true;
		return true;
	}
	return false;
}

void ADropZoneHUD::DrawRoundedPanel(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Border)
{
	DrawRect(Fill, X, Y, W, H);
	DrawLine(X, Y, X + W, Y, Border, 1.5f);
	DrawLine(X, Y + H, X + W, Y + H, Border, 1.5f);
	DrawLine(X, Y, X, Y + H, Border, 1.5f);
	DrawLine(X + W, Y, X + W, Y + H, Border, 1.5f);
}

void ADropZoneHUD::DrawCircleBtn(const FDropZoneButtonRect& Btn, const FLinearColor& BorderCol)
{
	const FLinearColor Fill = Btn.bActive ? FLinearColor(0.88f, 0.62f, 0.14f, 0.86f) : Btn.Color;
	if (Btn.bRect)
	{
		DrawRoundedPanel(Btn.Center.X - Btn.HalfSize.X, Btn.Center.Y - Btn.HalfSize.Y, Btn.HalfSize.X * 2.0f, Btn.HalfSize.Y * 2.0f, Fill, BorderCol);
	}
	else
	{
		const int32 Segs = 24;
		DrawRect(Fill, Btn.Center.X - Btn.Radius * 0.72f, Btn.Center.Y - Btn.Radius * 0.72f, Btn.Radius * 1.44f, Btn.Radius * 1.44f);
		for (int32 i = 0; i < Segs; ++i)
		{
			const float A0 = (float)i / Segs * 6.28318f;
			const float A1 = (float)(i + 1) / Segs * 6.28318f;
			DrawLine(
				Btn.Center.X + FMath::Cos(A0) * Btn.Radius, Btn.Center.Y + FMath::Sin(A0) * Btn.Radius,
				Btn.Center.X + FMath::Cos(A1) * Btn.Radius, Btn.Center.Y + FMath::Sin(A1) * Btn.Radius,
				BorderCol, 2.0f
			);
		}
	}
	float TW = 0.0f, TH = 0.0f;
	GetTextSize(Btn.Label, TW, TH, GEngine->GetSmallFont(), 1.15f);
	DrawText(Btn.Label, FLinearColor::White, Btn.Center.X - TW * 0.5f, Btn.Center.Y - TH * 0.5f, GEngine->GetSmallFont(), 1.15f);
}

void ADropZoneHUD::DrawCompass(float Cx, float Y, float YawDeg)
{
	const float W = 320.0f;
	DrawRoundedPanel(Cx - W * 0.5f, Y, W, 24.0f, FLinearColor(0.05f, 0.07f, 0.10f, 0.72f), FLinearColor(1, 1, 1, 0.25f));
	const int32 Deg = (FMath::RoundToInt(YawDeg) % 360 + 360) % 360;
	const FString Comp = FString::Printf(TEXT("W   NW   |  %03d°  |   N   NE   E"), Deg);
	float TW = 0.0f, TH = 0.0f;
	GetTextSize(Comp, TW, TH, GEngine->GetSmallFont(), 1.0f);
	DrawText(Comp, FLinearColor(0.95f, 0.80f, 0.30f), Cx - TW * 0.5f, Y + 4.0f, GEngine->GetSmallFont(), 1.0f);
}

void ADropZoneHUD::DrawMinimap(float X, float Y, float Size, AAlsCharacter* Char)
{
	DrawRoundedPanel(X, Y, Size, Size, FLinearColor(0.10f, 0.16f, 0.09f, 0.88f), FLinearColor(1, 1, 1, 0.45f));
	const float Cx = X + Size * 0.5f;
	const float Cy = Y + Size * 0.5f;
	// Crossroad lines
	DrawLine(X + 4, Cy, X + Size - 4, Cy, FLinearColor(0.30f, 0.32f, 0.34f), 4.0f);
	DrawLine(Cx, Y + 4, Cx, Y + Size - 4, FLinearColor(0.30f, 0.32f, 0.34f), 4.0f);
	if (Char)
	{
		const FVector PL = Char->GetActorLocation();
		const float Sc = (Size * 0.5f) / 4500.0f;
		for (const TWeakObjectPtr<ADropZoneLoot>& L : NearbyLoot)
		{
			if (!L.IsValid()) continue;
			const FVector D = L->GetActorLocation() - PL;
			DrawRect(FLinearColor(0.95f, 0.75f, 0.20f), Cx + D.Y * Sc - 2, Cy - D.X * Sc - 2, 4, 4);
		}
	}
	DrawRect(FLinearColor::White, Cx - 3, Cy - 3, 6, 6);
	DrawText(TEXT("UE 5.9 · ALS"), FLinearColor(1, 1, 1, 0.85f), X + 6, Y + Size - 16, GEngine->GetSmallFont(), 0.85f);
}

void ADropZoneHUD::DrawInventoryOverlay(float W, float H)
{
	DrawRect(FLinearColor(0.03f, 0.04f, 0.06f, 0.88f), 0, 0, W, H);
	DrawText(TEXT("BACKPACK & INVENTORY"), FLinearColor(0.95f, 0.75f, 0.20f), W * 0.08f, H * 0.08f, GEngine->GetMediumFont(), 1.2f);
	DrawRoundedPanel(W * 0.82f, H * 0.07f, 110.0f, 36.0f, FLinearColor(0.75f, 0.20f, 0.18f, 0.9f), FLinearColor::White);
	DrawText(TEXT("CLOSE"), FLinearColor::White, W * 0.82f + 30.0f, H * 0.07f + 9.0f, GEngine->GetSmallFont(), 1.1f);

	// Col 1: Ground Loot
	DrawRoundedPanel(W * 0.08f, H * 0.16f, W * 0.26f, H * 0.72f, FLinearColor(0.08f, 0.10f, 0.13f, 0.92f), FLinearColor(1, 1, 1, 0.22f));
	DrawText(TEXT("GROUND LOOT (TAP)"), FLinearColor(0.85f, 0.88f, 0.92f), W * 0.095f, H * 0.175f, GEngine->GetSmallFont(), 1.05f);
	for (int32 i = 0; i < FMath::Min(NearbyLoot.Num(), 10); ++i)
	{
		if (!NearbyLoot[i].IsValid()) continue;
		const float RY = H * 0.22f + i * 42.0f;
		DrawRoundedPanel(W * 0.09f, RY, W * 0.24f, 34.0f, FLinearColor(0.14f, 0.17f, 0.22f, 0.9f), NearbyLoot[i]->LootInfo.Tint);
		DrawText(NearbyLoot[i]->LootInfo.DisplayName, FLinearColor::White, W * 0.10f, RY + 8.0f, GEngine->GetSmallFont(), 1.0f);
	}

	// Col 2: Armor, Ammo & Meds
	DrawRoundedPanel(W * 0.36f, H * 0.16f, W * 0.28f, H * 0.72f, FLinearColor(0.08f, 0.10f, 0.13f, 0.92f), FLinearColor(1, 1, 1, 0.22f));
	DrawText(FString::Printf(TEXT("HELMET LV%d   |   VEST LV%d"), HelmetLv, VestLv), FLinearColor(0.30f, 0.90f, 0.95f), W * 0.38f, H * 0.20f, GEngine->GetSmallFont(), 1.1f);
	DrawText(FString::Printf(TEXT("5.56mm: %d"), AmmoReserve.FindRef(TEXT("556"))), FLinearColor::White, W * 0.38f, H * 0.28f, GEngine->GetSmallFont(), 1.05f);
	DrawText(FString::Printf(TEXT("7.62mm: %d"), AmmoReserve.FindRef(TEXT("762"))), FLinearColor::White, W * 0.38f, H * 0.34f, GEngine->GetSmallFont(), 1.05f);
	DrawText(FString::Printf(TEXT("9mm:    %d"), AmmoReserve.FindRef(TEXT("9mm"))), FLinearColor::White, W * 0.38f, H * 0.40f, GEngine->GetSmallFont(), 1.05f);
	DrawText(FString::Printf(TEXT("12G:    %d"), AmmoReserve.FindRef(TEXT("12G"))), FLinearColor::White, W * 0.38f, H * 0.46f, GEngine->GetSmallFont(), 1.05f);

	DrawRoundedPanel(W * 0.38f, H * 0.56f, W * 0.24f, 40.0f, FLinearColor(0.15f, 0.38f, 0.20f, 0.9f), FLinearColor::Green);
	DrawText(FString::Printf(TEXT("USE FIRST AID (%d)"), FirstAidCount), FLinearColor::White, W * 0.40f, H * 0.56f + 11.0f, GEngine->GetSmallFont(), 1.05f);
	DrawRoundedPanel(W * 0.38f, H * 0.66f, W * 0.24f, 40.0f, FLinearColor(0.12f, 0.32f, 0.48f, 0.9f), FLinearColor(0.25f, 0.85f, 0.98f));
	DrawText(FString::Printf(TEXT("USE ENERGY DRINK (%d)"), DrinkCount), FLinearColor::White, W * 0.40f, H * 0.66f + 11.0f, GEngine->GetSmallFont(), 1.05f);

	// Col 3: Weapon Slots
	DrawRoundedPanel(W * 0.66f, H * 0.16f, W * 0.26f, H * 0.72f, FLinearColor(0.08f, 0.10f, 0.13f, 0.92f), FLinearColor(1, 1, 1, 0.22f));
	for (int32 s = 0; s < 2; ++s)
	{
		const float SY = H * 0.22f + s * (H * 0.24f);
		const bool bAct = (s == ActiveSlot);
		DrawRoundedPanel(W * 0.68f, SY, W * 0.22f, H * 0.20f, bAct ? FLinearColor(0.20f, 0.24f, 0.14f, 0.95f) : FLinearColor(0.12f, 0.14f, 0.18f, 0.9f), bAct ? FLinearColor(0.95f, 0.75f, 0.20f) : FLinearColor(1, 1, 1, 0.2f));
		if (WeaponSlots[s].bOccupied)
		{
			const FDropZoneWeaponDef* Def = FDropZoneWeaponCatalog::Get().Find(WeaponSlots[s].WeaponId);
			const FString WName = Def ? Def->DisplayName : WeaponSlots[s].WeaponId;
			DrawText(FString::Printf(TEXT("SLOT %d: %s"), s + 1, *WName), FLinearColor(0.95f, 0.78f, 0.25f), W * 0.695f, SY + 14.0f, GEngine->GetSmallFont(), 1.15f);
			DrawText(FString::Printf(TEXT("MAG: %d  |  SCOPE: %dx"), WeaponSlots[s].AmmoInMag, WeaponSlots[s].ScopeZoom), FLinearColor::White, W * 0.695f, SY + 46.0f, GEngine->GetSmallFont(), 1.0f);
		}
		else
		{
			DrawText(FString::Printf(TEXT("SLOT %d: EMPTY"), s + 1), FLinearColor(0.6f, 0.6f, 0.6f), W * 0.695f, SY + 24.0f, GEngine->GetSmallFont(), 1.05f);
		}
	}
}

void ADropZoneHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;

	CanvasW = Canvas->SizeX;
	CanvasH = Canvas->SizeY;
	AAlsCharacter* Als = GetAlsChar();
	APlayerController* PC = GetOwningPlayerController();

	// Rebuild button layout dynamically for screen size
	Buttons.Reset();
	Buttons.Add({TEXT("fire_r"), TEXT("FIRE"), FVector2D(CanvasW - 150.0f, CanvasH - 165.0f), 48.0f, false, FVector2D::ZeroVector, FLinearColor(0.85f, 0.28f, 0.16f, 0.78f), bFireHeld});
	Buttons.Add({TEXT("fire_l"), TEXT("FIRE"), FVector2D(82.0f, CanvasH * 0.36f), 38.0f, false, FVector2D::ZeroVector, FLinearColor(0.85f, 0.28f, 0.16f, 0.72f), bFireHeld});
	Buttons.Add({TEXT("ads"), TEXT("ADS"), FVector2D(CanvasW - 64.0f, CanvasH - 250.0f), 34.0f, false, FVector2D::ZeroVector, FLinearColor(0.08f, 0.10f, 0.13f, 0.75f), bAdsHeld});
	const int32 CurZoom = WeaponSlots[ActiveSlot].bOccupied ? WeaponSlots[ActiveSlot].ScopeZoom : 1;
	Buttons.Add({TEXT("scope"), FString::Printf(TEXT("%dx"), CurZoom), FVector2D(CanvasW - 64.0f, CanvasH - 332.0f), 28.0f, false, FVector2D::ZeroVector, FLinearColor(0.08f, 0.10f, 0.13f, 0.75f), false});
	Buttons.Add({TEXT("jmp"), TEXT("JMP"), FVector2D(CanvasW - 64.0f, CanvasH - 165.0f), 32.0f, false, FVector2D::ZeroVector, FLinearColor(0.08f, 0.10f, 0.13f, 0.75f), false});
	const bool bCrh = Als && (Als->GetStance() == AlsStanceTags::Crouching);
	Buttons.Add({TEXT("crh"), TEXT("CRH"), FVector2D(CanvasW - 64.0f, CanvasH - 82.0f), 30.0f, false, FVector2D::ZeroVector, FLinearColor(0.08f, 0.10f, 0.13f, 0.75f), bCrh});
	Buttons.Add({TEXT("prn"), TEXT("ROLL"), FVector2D(CanvasW - 140.0f, CanvasH - 72.0f), 28.0f, false, FVector2D::ZeroVector, FLinearColor(0.08f, 0.10f, 0.13f, 0.75f), false});
	Buttons.Add({TEXT("rld"), TEXT("RLD"), FVector2D(CanvasW - 222.0f, CanvasH - 72.0f), 28.0f, false, FVector2D::ZeroVector, FLinearColor(0.08f, 0.10f, 0.13f, 0.75f), ReloadTimer > 0.0f});
	Buttons.Add({TEXT("bag"), TEXT("BAG"), FVector2D(CanvasW * 0.5f - 235.0f, CanvasH - 46.0f), 0.0f, true, FVector2D(34.0f, 24.0f), FLinearColor(0.10f, 0.12f, 0.16f, 0.85f), bBagOpen});
	Buttons.Add({TEXT("heal"), FString::Printf(TEXT("+%d"), FirstAidCount), FVector2D(CanvasW * 0.5f + 225.0f, CanvasH - 64.0f), 0.0f, true, FVector2D(24.0f, 16.0f), FLinearColor(0.14f, 0.36f, 0.20f, 0.86f), false});
	Buttons.Add({TEXT("drink"), FString::Printf(TEXT("D%d"), DrinkCount), FVector2D(CanvasW * 0.5f + 225.0f, CanvasH - 28.0f), 0.0f, true, FVector2D(24.0f, 16.0f), FLinearColor(0.12f, 0.30f, 0.45f, 0.86f), false});

	// Weapon slots (bottom center)
	for (int32 s = 0; s < 2; ++s)
	{
		const float SX = CanvasW * 0.5f + (s == 0 ? -96.0f : 96.0f);
		FString Lbl = TEXT("EMPTY");
		if (WeaponSlots[s].bOccupied)
		{
			const FDropZoneWeaponDef* Def = FDropZoneWeaponCatalog::Get().Find(WeaponSlots[s].WeaponId);
			const int32 Res = Def ? AmmoReserve.FindRef(Def->AmmoType) : 0;
			Lbl = FString::Printf(TEXT("%s  %d/%d"), Def ? *Def->DisplayName : *WeaponSlots[s].WeaponId, WeaponSlots[s].AmmoInMag, Res);
		}
		Buttons.Add({s == 0 ? TEXT("slot0") : TEXT("slot1"), Lbl, FVector2D(SX, CanvasH - 42.0f), 0.0f, true, FVector2D(90.0f, 26.0f), FLinearColor(0.08f, 0.10f, 0.12f, 0.86f), s == ActiveSlot});
	}

	if (bBagOpen)
	{
		DrawInventoryOverlay(CanvasW, CanvasH);
		return;
	}

	// Top-Left Status Badges
	DrawRoundedPanel(16, 16, 175, 24, FLinearColor(0.05f, 0.07f, 0.10f, 0.78f), FLinearColor(1, 1, 1, 0.25f));
	DrawText(FString::Printf(TEXT("KILLS: %d   |   %.0f FPS"), Kills, SmoothedFps), FLinearColor(0.95f, 0.78f, 0.25f), 26, 20, GEngine->GetSmallFont(), 1.0f);

	// Top-Center Compass & Top-Right Minimap
	const float YawDeg = PC ? PC->GetControlRotation().Yaw : 0.0f;
	DrawCompass(CanvasW * 0.5f, 16.0f, YawDeg);
	DrawMinimap(CanvasW - 134.0f, 16.0f, 118.0f, Als);

	// Feed messages
	for (int32 i = 0; i < Feed.Num(); ++i)
	{
		DrawText(Feed[i].Text, Feed[i].Color, CanvasW * 0.5f - 110.0f, 52.0f + i * 20.0f, GEngine->GetSmallFont(), 1.0f);
	}

	// Center Crosshair / 2x-6x Scope Overlay
	const float Cx = CanvasW * 0.5f;
	const float Cy = CanvasH * 0.5f;
	if (bAdsHeld && CurZoom > 1)
	{
		DrawLine(Cx - 120, Cy, Cx + 120, Cy, FLinearColor::Black, 1.5f);
		DrawLine(Cx, Cy - 120, Cx, Cy + 120, FLinearColor::Black, 1.5f);
		DrawRect(FLinearColor::Red, Cx - 2, Cy - 2, 4, 4);
	}
	else
	{
		const float Gap = 8.0f + RecoilPitchAccum * 3.0f;
		DrawLine(Cx - Gap - 8, Cy, Cx - Gap, Cy, FLinearColor::White, 2.0f);
		DrawLine(Cx + Gap, Cy, Cx + Gap + 8, Cy, FLinearColor::White, 2.0f);
		DrawLine(Cx, Cy - Gap - 8, Cx, Cy - Gap, FLinearColor::White, 2.0f);
		DrawLine(Cx, Cy + Gap, Cx, Cy + Gap + 8, FLinearColor::White, 2.0f);
	}

	// Hitmarker
	if (HitmarkerTimer > 0.0f)
	{
		const FLinearColor HC = bLastHitHead ? FLinearColor::Red : FLinearColor::White;
		DrawLine(Cx - 14, Cy - 14, Cx - 5, Cy - 5, HC, 2.5f);
		DrawLine(Cx + 5, Cy + 5, Cx + 14, Cy + 14, HC, 2.5f);
		DrawLine(Cx + 14, Cy - 14, Cx + 5, Cy - 5, HC, 2.5f);
		DrawLine(Cx - 5, Cy + 5, Cx - 14, Cy + 14, HC, 2.5f);
	}

	// HP & Boost Bar above weapon slots
	const float BarW = 360.0f;
	const float BX = Cx - BarW * 0.5f;
	const float BY = CanvasH - 86.0f;
	DrawRoundedPanel(BX, BY, BarW, 12.0f, FLinearColor(0.05f, 0.07f, 0.10f, 0.85f), FLinearColor(1, 1, 1, 0.35f));
	DrawRect(FLinearColor(0.92f, 0.94f, 0.96f), BX + 2, BY + 2, (BarW - 4) * FMath::Clamp(Health / 100.0f, 0.0f, 1.0f), 8.0f);
	if (Boost > 0.0f)
	{
		DrawRect(FLinearColor(0.25f, 0.80f, 0.98f), BX + 2, BY - 4, (BarW - 4) * FMath::Clamp(Boost / 100.0f, 0.0f, 1.0f), 3.0f);
	}

	// Nearby Loot Tray (left side above joystick)
	if (NearbyLoot.Num() > 0)
	{
		DrawText(TEXT("NEARBY LOOT (TAP)"), FLinearColor(0.95f, 0.78f, 0.25f), CanvasW * 0.02f, CanvasH * 0.21f, GEngine->GetSmallFont(), 0.95f);
		for (int32 i = 0; i < FMath::Min(NearbyLoot.Num(), 5); ++i)
		{
			if (!NearbyLoot[i].IsValid()) continue;
			const float LY = CanvasH * 0.25f + i * 38.0f;
			DrawRoundedPanel(CanvasW * 0.02f, LY, CanvasW * 0.22f, 32.0f, FLinearColor(0.08f, 0.10f, 0.13f, 0.85f), NearbyLoot[i]->LootInfo.Tint);
			DrawText(NearbyLoot[i]->LootInfo.DisplayName, FLinearColor::White, CanvasW * 0.03f, LY + 7.0f, GEngine->GetSmallFont(), 0.95f);
		}
	}

	// Floating Virtual Joystick visual
	const FVector2D JCenter = (JoyFinger >= 0) ? JoyOrigin : FVector2D(135.0f, CanvasH - 135.0f);
	const FVector2D JKnob = JCenter + JoyVec * 54.0f;
	DrawCircleBtn({TEXT(""), TEXT(""), JCenter, 54.0f, false, FVector2D::ZeroVector, FLinearColor(1, 1, 1, 0.10f), false}, FLinearColor(1, 1, 1, 0.40f));
	DrawCircleBtn({TEXT(""), TEXT(""), JKnob, 22.0f, false, FVector2D::ZeroVector, FLinearColor(1, 1, 1, 0.35f), false}, FLinearColor::White);
	if (bAutoRun)
	{
		DrawRoundedPanel(JCenter.X - 24, JCenter.Y - 82, 48, 18, FLinearColor(0.95f, 0.72f, 0.18f, 0.9f), FLinearColor::White);
		DrawText(TEXT("LOCK"), FLinearColor::Black, JCenter.X - 16, JCenter.Y - 80, GEngine->GetSmallFont(), 0.85f);
	}

	// Draw all HUD Buttons
	for (const FDropZoneButtonRect& B : Buttons)
	{
		DrawCircleBtn(B, B.bActive ? FLinearColor(0.95f, 0.78f, 0.25f) : FLinearColor(1, 1, 1, 0.42f));
	}
}
