#include "ZoneGameMode.h"

#include "StalkerMP/StalkerMP.h"
#include "StalkerMP/StalkerMPGameInstance.h"
#include "StalkerMP/GameModes/BR/Actors/BRBlowoutActor.h"
#include "StalkerMP/Items/ItemSpawners/ItemSpawner.h"
#include "StalkerMP/Levels/WeatherActor.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "EngineUtils.h"
#include "TimerManager.h"

void AZoneGameMode::OnGamemodeLevelLoaded()
{
	Super::OnGamemodeLevelLoaded();
	// The level data actor can begin play before the spawners have collected their regions.
	GetWorldTimerManager().SetTimerForNextTick(this, &AZoneGameMode::StartWorld);
}

void AZoneGameMode::StartWorld()
{
	if (bWorldReady)
	{
		return;
	}

	for (TActorIterator<ABRBlowoutActor> It(GetWorld()); It; ++It)
	{
		It->SetEnabled(false);
	}

	int32 LootSpots = 0;
	for (TActorIterator<AItemSpawner> It(GetWorld()); It; ++It)
	{
		LootSpots += It->SpawnItems();
	}

	if (IsValid(WeatherActor))
	{
		const int32 Minutes = GetGameInstance<UStalkerMPGameInstance>()->GetIntSettingValue(
			ESettingsType::Server, TEXT("Zone_DayLengthMinutes"), 240);
		WeatherActor->StartDayCycle(Minutes);
	}
	bWorldReady = true;
	UE_LOG(LogStalkerGameMode, Log, TEXT("Zone ready lootSpots=%d players=%d"), LootSpots, GetNumPlayers());

	// Standalone and early connections may arrive before the gameplay layer.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		EnterZone(It->Get());
	}
}

void AZoneGameMode::HandleStartingNewPlayer_Implementation(APlayerController* Player)
{
	Super::HandleStartingNewPlayer_Implementation(Player);
	if (bWorldReady)
	{
		EnterZone(Player);
	}
}

void AZoneGameMode::EnterZone(APlayerController* Player)
{
	if (!IsValid(Player) || Player->GetPawn())
	{
		return;
	}
	RestartPlayer(Player);
	if (Cast<APlayerCharacter>(Player->GetPawn()))
	{
		UE_LOG(LogStalkerPlayer, Log, TEXT("Entered Zone controller=%s clock=%d"),
			*Player->GetName(), IsValid(WeatherActor) ? WeatherActor->GetCurrentTime() : -1);
	}
	else
	{
		UE_LOG(LogStalkerPlayer, Warning, TEXT("Failed to spawn Zone character for %s"), *Player->GetName());
	}
}
