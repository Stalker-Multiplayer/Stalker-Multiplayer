#include "ZoneGameMode.h"

#include "StalkerMP/StalkerMP.h"
#include "StalkerMP/DevTools/DevToolsComponent.h"
#include "StalkerMP/DevTools/ZatonBenchmark.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "StalkerMP/StalkerMPGameInstance.h"
#include "StalkerMP/Online/StalkerSessionSubsystem.h"
#include "StalkerMP/GameModes/BR/Actors/BRBlowoutActor.h"
#include "StalkerMP/Items/ItemSpawners/ItemSpawner.h"
#include "StalkerMP/Levels/WeatherActor.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/Items/ItemSpawners/ItemSpawnRegion.h"
#include "StalkerMP/DataClasses/BaseLevelDataActor.h"
#include "StalkerMP/GameModes/BaseGameState.h"
#include "Engine/Level.h"
#include "Engine/LevelStreaming.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

FName AZoneGameMode::GetGameplayLayer() const
{
	// Both maps still keep their gameplay actors in the original BR layer.
	return FName(*(UGameplayStatics::GetCurrentLevelName(this, true) + TEXT("_BR")));
}

void AZoneGameMode::BeginPlay()
{
	Super::BeginPlay();

	const FName LayerName = GetGameplayLayer();
	const bool bDevelop = UGameplayStatics::GetCurrentLevelName(this, true) == TEXT("Develop");
	GameplayLayer = UGameplayStatics::GetStreamingLevel(this, LayerName);
	if (bDevelop)
	{
		DevelopLayer = UGameplayStatics::GetStreamingLevel(this, TEXT("Develop_Test"));
	}
	if (!GameplayLayer || (bDevelop && !DevelopLayer))
	{
		UE_LOG(LogStalkerGameMode, Error, TEXT("Zone missing required sublevel %s"),
			!GameplayLayer ? *LayerName.ToString() : TEXT("Develop_Test"));
		return;
	}

	GameplayLayer->OnLevelShown.AddUniqueDynamic(this, &AZoneGameMode::OnLayerShown);
	if (DevelopLayer)
	{
		DevelopLayer->OnLevelShown.AddUniqueDynamic(this, &AZoneGameMode::OnLayerShown);
	}

	UE_LOG(LogStalkerGameMode, Log, TEXT("Loading sublevel=%s"), *LayerName.ToString());
	FLatentActionInfo Load;
	Load.CallbackTarget = this;
	Load.UUID = 1;
	UGameplayStatics::LoadStreamLevel(this, LayerName, true, true, Load);
	if (DevelopLayer)
	{
		Load.UUID = 2;
		UGameplayStatics::LoadStreamLevel(this, TEXT("Develop_Test"), true, true, Load);
	}
	OnLayerShown(); // Already visible in PIE or after travel.
}

void AZoneGameMode::OnLayerShown()
{
	if (StartWorldTimer.IsValid() || !GameplayLayer->IsLevelVisible() || (DevelopLayer && !DevelopLayer->IsLevelVisible()))
	{
		return;
	}

	// Leave the streaming callback before spawning actors. A layer already visible in
	// BeginPlay can also precede BeginPlay of the persistent weather actor.
	StartWorldTimer = GetWorldTimerManager().SetTimerForNextTick(this, &AZoneGameMode::StartWorld);
}

void AZoneGameMode::StopWatchingLayers()
{
	if (GameplayLayer)
	{
		GameplayLayer->OnLevelShown.RemoveDynamic(this, &AZoneGameMode::OnLayerShown);
	}
	if (DevelopLayer)
	{
		DevelopLayer->OnLevelShown.RemoveDynamic(this, &AZoneGameMode::OnLayerShown);
	}
}

void AZoneGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
	StopWatchingLayers();
	GetWorldTimerManager().ClearTimer(StartWorldTimer);
	Super::EndPlay(Reason);
}

void AZoneGameMode::StartWorld()
{
	StartWorldTimer.Invalidate();
	if (!GameplayLayer->IsLevelVisible() || (DevelopLayer && !DevelopLayer->IsLevelVisible()))
	{
		return;
	}
#if WITH_DEV_AUTOMATION_TESTS
	// Hold this boundary for Gauntlet until a real connection enters the normal queue.
	// A fixed delay would race the editor client's startup on cold machines.
	if (PendingPlayers.IsEmpty() && GetNetMode() == NM_DedicatedServer
		&& FParse::Param(FCommandLine::Get(), TEXT("ZoneTestEarlyJoin")))
	{
		UE_LOG(LogStalkerGameMode, Log, TEXT("Zone awaiting early join"));
		return;
	}
#endif
	StopWatchingLayers();

	ABaseGameState* State = GetGameState<ABaseGameState>();
	if (!State || !ABaseLevelDataActor::FindInLayer(GameplayLayer))
	{
		UE_LOG(LogStalkerGameMode, Error, TEXT("Zone requires BaseGameState and one level data actor in %s"), *GetGameplayLayer().ToString());
		return;
	}
	if (State->IsWorldReady())
	{
		return;
	}

	for (TActorIterator<AWeatherActor> It(GetWorld()); It; ++It)
	{
		if (WeatherActor)
		{
			UE_LOG(LogStalkerGameMode, Error, TEXT("Zone found more than one weather actor"));
			return;
		}
		WeatherActor = *It;
	}
	if (!IsValid(WeatherActor) || !WeatherActor->IsWeatherReady())
	{
		UE_LOG(LogStalkerGameMode, Error, TEXT("Zone requires an initialized weather actor"));
		return;
	}

	TArray<AItemSpawner*> Spawners;
	TArray<AItemSpawnRegion*> Regions;
	for (AActor* Actor : GameplayLayer->GetLoadedLevel()->Actors)
	{
		if (!IsValid(Actor))
		{
			continue;
		}
		if (AItemSpawner* Spawner = Cast<AItemSpawner>(Actor))
		{
			Spawners.Add(Spawner);
		}
		else if (AItemSpawnRegion* Region = Cast<AItemSpawnRegion>(Actor))
		{
			Regions.Add(Region);
		}
		else if (ABRBlowoutActor* Blowout = Cast<ABRBlowoutActor>(Actor))
		{
			Blowout->SetEnabled(false);
		}
	}
	if (Spawners.IsEmpty() || Regions.IsEmpty())
	{
		UE_LOG(LogStalkerGameMode, Error, TEXT("Zone has no loot spawners or regions in %s"), *GetGameplayLayer().ToString());
		return;
	}

	const FString MapName = UGameplayStatics::GetCurrentLevelName(this, true);
	UE_LOG(LogStalkerGameMode, Log, TEXT("Sublevel loaded map=%s mode=Zone"), *MapName);
	if (!ZatonBenchmark::IsEnabled(GetWorld()))
	{
		UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
		const int32 Minutes = Settings ? Settings->GetIntSettingValue(ESettingsType::Server, TEXT("Zone_DayLengthMinutes"), 240) : 240;
		if (!WeatherActor->StartDayCycle(Minutes))
		{
			UE_LOG(LogStalkerGameMode, Error, TEXT("Zone could not start the day cycle"));
			return;
		}
	}

	int32 LootSpots = 0;
	for (AItemSpawner* Spawner : Spawners)
	{
		LootSpots += Spawner->SpawnItems(Regions);
	}
	if (LootSpots == 0)
	{
		UE_LOG(LogStalkerGameMode, Error, TEXT("No loot was placed in %s"), *GetGameplayLayer().ToString());
		return;
	}
	State->SetReadyGameplayLayer(GetGameplayLayer());
	if (GetNetMode() != NM_Standalone)
	{
		if (UStalkerSessionSubsystem* Sessions = UGameInstance::GetSubsystem<UStalkerSessionSubsystem>(GetGameInstance()))
		{
			Sessions->PublishServer(TEXT("Zone"), MapName);
		}
	}
	UE_LOG(LogStalkerGameMode, Log, TEXT("Zone ready lootSpots=%d players=%d"), LootSpots, GetNumPlayers());

	const auto Waiting = MoveTemp(PendingPlayers);
	for (const TWeakObjectPtr<APlayerController>& Player : Waiting)
	{
		EnterZone(Player.Get());
	}
}

void AZoneGameMode::HandleStartingNewPlayer_Implementation(APlayerController* Player)
{
	const ABaseGameState* State = GetGameState<ABaseGameState>();
	if (State && State->IsWorldReady())
	{
		EnterZone(Player);
	}
	else
	{
		PendingPlayers.AddUnique(Player);
		UE_LOG(LogStalkerPlayer, Log, TEXT("Waiting for Zone controller=%s"), *GetNameSafe(Player));
#if WITH_DEV_AUTOMATION_TESTS
		if (GameplayLayer && FParse::Param(FCommandLine::Get(), TEXT("ZoneTestEarlyJoin")))
		{
			OnLayerShown();
		}
#endif
	}
}

bool AZoneGameMode::PlayerCanRestart_Implementation(APlayerController* Player)
{
	const ABaseGameState* State = GetGameState<ABaseGameState>();
	return State && State->IsWorldReady() && Super::PlayerCanRestart_Implementation(Player);
}

void AZoneGameMode::Logout(AController* Exiting)
{
	PendingPlayers.RemoveAll([Exiting](const TWeakObjectPtr<APlayerController>& Player)
	{
		return !Player.IsValid() || Player.Get() == Exiting;
	});
	Super::Logout(Exiting);
}

void AZoneGameMode::EnterZone(APlayerController* Player)
{
	if (!IsValid(Player) || Player->GetPawn())
	{
		return;
	}
	if (GetNetMode() == NM_Standalone && FParse::Param(FCommandLine::Get(), TEXT("PreviewMap")))
	{
		// Keep the world origin in front of the camera for the first Cascade MacroUV projection.
		RespawnAsPawn(Cast<ABasePlayerController>(Player),
			LoadClass<APawn>(nullptr, TEXT("/Game/Pawns/Spectator/SpectatorBP.SpectatorBP_C")),
			FTransform(FVector(-10, 0, 1000)));
		ZatonBenchmark::Start(*Player, WeatherActor);
		return;
	}

	UDevToolsComponent::GrantTo(Player);
	Super::HandleStartingNewPlayer_Implementation(Player);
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
