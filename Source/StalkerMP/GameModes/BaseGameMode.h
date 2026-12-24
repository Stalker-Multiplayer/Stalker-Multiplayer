#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BaseGameMode.generated.h"

class ABasePlayerController;

UCLASS()
class STALKERMP_API ABaseGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABaseGameMode();

	APawn* RespawnAsPawn(ABasePlayerController* PlayerController, TSubclassOf<APawn> PawnClass,
		FTransform SpawnTransform, bool AutoPossess = true, bool DestroyOldPawn = false);
};
