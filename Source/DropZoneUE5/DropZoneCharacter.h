#pragma once

#include "CoreMinimal.h"
#include "AlsCharacter.h"
#include "DropZoneCharacter.generated.h"

UENUM(BlueprintType)
enum class EDropZoneSurface : uint8
{
	Grass,
	Road,
	Concrete,
	Wood
};

UCLASS()
class DROPZONEUE5_API ADropZoneCharacter : public AAlsCharacter
{
	GENERATED_BODY()

public:
	ADropZoneCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "DropZone|Combat")
	void FireBallisticRound(float MuzzleSpeedCmPerSec = 90000.0f, float GravityScale = 1.0f);

	UFUNCTION(BlueprintCallable, Category = "DropZone|Audio")
	EDropZoneSurface DetectGroundSurface() const;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "DropZone|Movement")
	float MobileAcceleration = 2800.0f;

	UPROPERTY(EditDefaultsOnly, Category = "DropZone|Movement")
	float MobileBrakingDeceleration = 2600.0f;

	UPROPERTY(EditDefaultsOnly, Category = "DropZone|Movement")
	float MobileJumpZVelocity = 520.0f;
};
