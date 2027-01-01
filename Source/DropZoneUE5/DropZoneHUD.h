#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DropZoneTypes.h"
#include "DropZoneHUD.generated.h"

class AAlsCharacter;
class ADropZoneLoot;
class SDropZoneTouchLayer;

struct FDropZoneButtonRect
{
	FString Id;
	FString Label;
	FVector2D Center = FVector2D::ZeroVector;
	float Radius = 36.0f;
	bool bRect = false;
	FVector2D HalfSize = FVector2D(40.0f, 24.0f);
	FLinearColor Color = FLinearColor(0.08f, 0.10f, 0.13f, 0.72f);
	bool bActive = false;
};

UCLASS()
class DROPZONEUE5_API ADropZoneHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void DrawHUD() override;

	// Touch callbacks from FDropZoneTouchProcessor
	bool OnTouchDown(int32 FingerId, const FVector2D& NormPos);
	bool OnTouchMove(int32 FingerId, const FVector2D& NormPos);
	bool OnTouchUp(int32 FingerId, const FVector2D& NormPos);

	// Inventory & Combat Actions
	void ToggleBag();
	void PickupLootActor(ADropZoneLoot* LootActor);
	void SelectWeaponSlot(int32 SlotIdx);
	void StartReload();
	void CycleScope();
	void UseFirstAid();
	void UseEnergyDrink();
	void NotifyTargetHit(bool bHeadshot);

	// State exposed for HUD
	UPROPERTY(BlueprintReadOnly) TArray<FDropZoneWeaponSlot> WeaponSlots;
	UPROPERTY(BlueprintReadOnly) int32 ActiveSlot = 0;
	UPROPERTY(BlueprintReadOnly) TMap<FString, int32> AmmoReserve;
	UPROPERTY(BlueprintReadOnly) float Health = 100.0f;
	UPROPERTY(BlueprintReadOnly) float Boost = 0.0f;
	UPROPERTY(BlueprintReadOnly) int32 HelmetLv = 1;
	UPROPERTY(BlueprintReadOnly) int32 VestLv = 1;
	UPROPERTY(BlueprintReadOnly) int32 FirstAidCount = 2;
	UPROPERTY(BlueprintReadOnly) int32 DrinkCount = 2;
	UPROPERTY(BlueprintReadOnly) int32 Kills = 0;

private:
	AAlsCharacter* GetAlsChar() const;
	void FireActiveWeapon();
	void UpdateMovementAndTimers(float DeltaSeconds);
	void DrawCircleBtn(const FDropZoneButtonRect& Btn, const FLinearColor& BorderCol);
	void DrawRoundedPanel(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Border);
	void DrawCompass(float Cx, float Y, float YawDeg);
	void DrawMinimap(float X, float Y, float Size, AAlsCharacter* Char);
	void DrawInventoryOverlay(float W, float H);
	void PushFeed(const FString& Msg, const FLinearColor& Col = FLinearColor::White);

	TSharedPtr<SDropZoneTouchLayer> TouchLayer;
	TArray<FDropZoneButtonRect> Buttons;

	// Multitouch finger assignments
	int32 JoyFinger = -1;
	FVector2D JoyOrigin = FVector2D::ZeroVector;
	FVector2D JoyCurrent = FVector2D::ZeroVector;
	FVector2D JoyVec = FVector2D::ZeroVector;
	bool bAutoRun = false;

	int32 LookFinger = -1;
	FVector2D LookLast = FVector2D::ZeroVector;

	int32 FireFinger = -1;
	int32 FireLeftFinger = -1;
	FVector2D FireLast = FVector2D::ZeroVector;
	bool bFireHeld = false;
	bool bAdsHeld = false;
	bool bSemiReleased = true;
	bool bBagOpen = false;
	bool bLeanLeft = false;
	bool bLeanRight = false;

	float FireCooldown = 0.0f;
	float ReloadTimer = 0.0f;
	float ReloadDuration = 1.9f;
	float HitmarkerTimer = 0.0f;
	bool bLastHitHead = false;
	float RecoilPitchAccum = 0.0f;
	float TargetFov = 80.0f;
	float CurrentFov = 80.0f;
	float CanvasW = 1280.0f;
	float CanvasH = 720.0f;
	float SmoothedFps = 60.0f;
	float FootstepTimer = 0.0f;
	bool bSoldierCustomized = false;
	FString LastEquippedWeaponId;

	UPROPERTY() TObjectPtr<UStaticMeshComponent> EquippedGunMesh;

	struct FFeedEntry { FString Text; FLinearColor Color; float TimeLeft; };
	TArray<FFeedEntry> Feed;
	TArray<TWeakObjectPtr<ADropZoneLoot>> NearbyLoot;
};
