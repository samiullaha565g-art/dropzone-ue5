#include "DropZoneGameMode.h"
#include "DropZoneHUD.h"
#include "AlsCharacterExample.h"
#include "UObject/ConstructorHelpers.h"

ADropZoneGameMode::ADropZoneGameMode()
{
	HUDClass = ADropZoneHUD::StaticClass();
	DefaultPawnClass = AAlsCharacterExample::StaticClass();

	static ConstructorHelpers::FClassFinder<APawn> AlsBpPawn(TEXT("/ALS/ALSExtras/Blueprints/BP_Als_Character"));
	if (AlsBpPawn.Succeeded() && AlsBpPawn.Class)
	{
		DefaultPawnClass = AlsBpPawn.Class;
	}
}
