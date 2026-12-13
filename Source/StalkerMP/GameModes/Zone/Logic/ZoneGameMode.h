#pragma once

#include "StalkerMP/GameModes/BaseGameMode.h"
#include "ZoneGameMode.generated.h"

UCLASS()
class STALKERMP_API AZoneGameMode : public ABaseGameMode
{
	GENERATED_BODY()

public:
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* Player) override;

protected:
	virtual FString GetGameModeName() override { return TEXT("Zone"); }
	// Both maps still store their loot regions and player starts in the original layer.
	virtual FString GetGameplayLayer() override { return TEXT("BR"); }
	virtual void OnGamemodeLevelLoaded() override;

private:
	void StartWorld();
	void EnterZone(APlayerController* Player);
	bool bWorldReady = false;
};
