#pragma once

#include "StalkerMP/GameModes/BaseGameMode.h"
#include "ZoneGameMode.generated.h"

class AWeatherActor;
class ULevelStreaming;

UCLASS()
class STALKERMP_API AZoneGameMode : public ABaseGameMode
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* Player) override;
	virtual bool PlayerCanRestart_Implementation(APlayerController* Player) override;
	virtual void Logout(AController* Exiting) override;

private:
	FName GetGameplayLayer() const;

	UFUNCTION()
	void OnLayerShown();

	void StopWatchingLayers();
	void StartWorld();
	void EnterZone(APlayerController* Player);

	UPROPERTY()
	TObjectPtr<ULevelStreaming> GameplayLayer;

	UPROPERTY()
	TObjectPtr<ULevelStreaming> DevelopLayer;

	UPROPERTY()
	TObjectPtr<AWeatherActor> WeatherActor;

	FTimerHandle StartWorldTimer;
	TArray<TWeakObjectPtr<APlayerController>> PendingPlayers;
};
