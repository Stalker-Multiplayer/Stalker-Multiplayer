// Fill out your copyright notice in the Description page of Project Settings.

#include "BRGameMode.h"

#include "StalkerMP/GameModes/BR/Actors/BRZoneActor.h"
#include "StalkerMP/GameModes/BR/Actors/BRBlowoutActor.h"
#include "StalkerMP/GameModes/BR/Actors/BRLevelDataActor.h"
#include "StalkerMP/GameModes/BR/Actors/BRSafeZoneActor.h"
#include "StalkerMP/GameModes/BR/Logic/BRPlayerController.h"
#include "StalkerMP/GameModes/BR/Logic/BRGameState.h"
#include "StalkerMP/GameModes/BR/Logic/BRPlayerState.h"
#include "StalkerMP/Items/ItemSpawners/ItemSpawner.h"
#include "StalkerMP/Items/DeadBodyBackpack.h"
#include "StalkerMP/Items/BaseItem.h"
#include "StalkerMP/Items/FirearmWeaponItem.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/Pawns/Spectator/Spectator.h"
#include "StalkerMP/Levels/WeatherActor.h"
#include "StalkerMP/StalkerMPGameInstance.h"
#include "StalkerMP/SMPFunctions.h"

#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Engine/Public/TimerManager.h"
#include "Engine/PlayerStartPIE.h"
#include "Engine/World.h"
#include "EngineUtils.h"


const FString ABRGameMode::MIN_PLAYERS_TO_START_SETTING_KEY = "BR_MinPlayersToStart";
const FString ABRGameMode::GAME_START_DELAY_SETTING_KEY = "BR_GameStartDelay";
const FString ABRGameMode::POST_FINISH_RESET_DELAY_SETTING_KEY = "BR_PostFinishResetDelay";
const FString ABRGameMode::EARLIEST_START_TIME_SETTING_KEY = "BR_EarliestPossibleTimeOfDayForMatchStart";
const FString ABRGameMode::LATEST_START_TIME_SETTING_KEY = "BR_LatestPossibleTimeOfDayForMatchStart";
const FString ABRGameMode::GAME_TIME_PASS_SETTING_KEY = "BR_TimeOfDayPassDuringMatch";
const FString ABRGameMode::USE_ZONE_CIRCLE = "BR_UseZoneCircle";


void ABRGameMode::OnGamemodeLevelLoaded()
{
	Super::OnGamemodeLevelLoaded();

	MinPlayersToStart = GetGameInstance<UStalkerMPGameInstance>()->GetIntSettingValue(ESettingsType::Server, MIN_PLAYERS_TO_START_SETTING_KEY, MinPlayersToStart);
	StartGameDelay = GetGameInstance<UStalkerMPGameInstance>()->GetIntSettingValue(ESettingsType::Server, GAME_START_DELAY_SETTING_KEY, StartGameDelay);
	RestartGameDelay = GetGameInstance<UStalkerMPGameInstance>()->GetIntSettingValue(ESettingsType::Server, POST_FINISH_RESET_DELAY_SETTING_KEY, RestartGameDelay);

	MinPlayersToStart = FMath::Max(MinPlayersToStart, 1);
	if (StartGameDelay < 2)
	{
		StartGameDelay = 2;
	}
	if (RestartGameDelay < 1)
	{
		RestartGameDelay = 1;
	}

	EarliestStartTime = USMPFunctions::ParseTimeString(GetGameInstance<UStalkerMPGameInstance>()->GetStringSettingValue(ESettingsType::Server, EARLIEST_START_TIME_SETTING_KEY, "07:00:00"));
	LatestStartTime = USMPFunctions::ParseTimeString(GetGameInstance<UStalkerMPGameInstance>()->GetStringSettingValue(ESettingsType::Server, LATEST_START_TIME_SETTING_KEY, "16:00:00"));
	GameTimePass = USMPFunctions::ParseTimeString(GetGameInstance<UStalkerMPGameInstance>()->GetStringSettingValue(ESettingsType::Server, GAME_TIME_PASS_SETTING_KEY, "3:00:00"));

	UseZoneCircle = GetGameInstance<UStalkerMPGameInstance>()->GetIntSettingValue(ESettingsType::Server, USE_ZONE_CIRCLE, UseZoneCircle) > 0;

	GetGameState<ABRGameState>()->SetMinPlayersToStart(MinPlayersToStart);

	for (TActorIterator<ABRLevelDataActor> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		ABRLevelDataActor* LevelDataActor = *ActorItr;

		ZoneActor = LevelDataActor->ZoneActor;
		BlowoutActor = LevelDataActor->BlowoutActor;

		break;
	}

	if (IsValid(ZoneActor))
	{
		ZoneActor->SetEnabled(UseZoneCircle);
	}
	if (IsValid(BlowoutActor))
	{
		BlowoutActor->SetEnabled(!UseZoneCircle);
	}

	for (TActorIterator<AItemSpawner> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		AItemSpawner* ItemSpawner = *ActorItr;

		ItemSpawners.Add(ItemSpawner);
	}

	RestartGame();
}

FString ABRGameMode::GetGameModeName()
{
	return "BR";
}

void ABRGameMode::HandleStartingNewPlayer_Implementation(APlayerController* PlayerController)
{
	Super::HandleStartingNewPlayer_Implementation(PlayerController);

	ABRPlayerController* BRPlayerController = Cast<ABRPlayerController>(PlayerController);
	if (!BRPlayerController)
	{
		return;
	}

	FTransform SpawnTransform;
	if (IsValid(PlayerStartPIE))
	{
		SpawnTransform = PlayerStartPIE->GetActorTransform();
	}
	else
	{
		TArray<AActor*> AllPlayerStarts;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), AllPlayerStarts);
		if (AllPlayerStarts.Num() > 0)
		{
			SpawnTransform = AllPlayerStarts[UKismetMathLibrary::RandomInteger(AllPlayerStarts.Num())]->GetActorTransform();
		}
	}
	RespawnAsPawn(BRPlayerController, PlayerSpectatorClass, SpawnTransform);

	ABRGameState* BRGameState = GetGameState<ABRGameState>();
	if (BRGameState->GetMatchState() == EMatchState::InLobby && BRGameState->PlayerArray.Num() >= MinPlayersToStart)
	{
		LaunchGameStartTimer();
	}
}

void ABRGameMode::Logout(AController* Exiting)
{
	if (!Exiting)
	{
		return;
	}

	APawn* LeavingPawn = Exiting->GetPawn();
	Super::Logout(Exiting);

	ABRGameState* BRGameState = GetGameState<ABRGameState>();
	const EMatchState MatchState = BRGameState->GetMatchState();
	APlayerCharacter* Character = Cast<APlayerCharacter>(LeavingPawn);
	const bool RemovedSurvivor = Character && AliveCharacters.Remove(Character) > 0;
	if (IsValid(LeavingPawn) && (!Character || !Character->GetIsDead()))
	{
		LeavingPawn->Destroy();
	}

	if (MatchState == EMatchState::Starting && BRGameState->PlayerArray.Num() < MinPlayersToStart && IsValid(WeatherActor))
	{
		WeatherActor->Multicast_PauseChangingWeather();
	}

	if (BRGameState->PlayerArray.Num() == 0)
	{
		RestartGame();
		return;
	}

	if (MatchState == EMatchState::Starting && BRGameState->PlayerArray.Num() < MinPlayersToStart)
	{
		GetWorld()->GetTimerManager().ClearTimer(StartCountdownTimerHandle);
		GetWorld()->GetTimerManager().ClearTimer(AfterGameTimerHandle);
		GameStartTimer = StartGameDelay;
		BRGameState->SetGameStartTimer(GameStartTimer);
		BRGameState->SetMatchState(EMatchState::InLobby);
	}
	else if (MatchState == EMatchState::Ongoing && RemovedSurvivor)
	{
		UpdateSurvivors();
	}
}

void ABRGameMode::UpdateSurvivors()
{
	GetGameState<ABRGameState>()->SetPlayersAliveCount(AliveCharacters.Num());
	if (AliveCharacters.Num() <= 1)
	{
		StopGame();
		GetWorld()->GetTimerManager().SetTimer(AfterGameTimerHandle, this, &ABRGameMode::RestartGame, RestartGameDelay, false);
	}
}

void ABRGameMode::GrantStartingItems(APlayerCharacter* PlayerCharacter)
{
	for (FBRItemsToGrantOnSpawnList ItemsToGrantOnSpawnList : ItemsToGrantOnSpawn)
	{
		TArray<FBRGrantableItem> ItemsList = ItemsToGrantOnSpawnList.ItemsList;

		if (ItemsList.Num() > 0)
		{
			int ItemNumber = UKismetMathLibrary::RandomInteger(ItemsList.Num());

			FActorSpawnParameters SpawnInfo = FActorSpawnParameters();
			ABaseItem* SpawnedItem = GetWorld()->SpawnActor<ABaseItem>(
				ItemsList[ItemNumber].ItemClass,
				PlayerCharacter->GetTransform().GetLocation(),
				FRotator(0, 0, 0),
				SpawnInfo);

			if (!SpawnedItem)
			{
				continue;
			}

			if (ItemsList[ItemNumber].IfWeaponThenFullyLoaded) {
				if (AFirearmWeaponItem* WeaponItem = Cast<AFirearmWeaponItem>(SpawnedItem)) {
					WeaponItem->SetAmmo(WeaponItem->GetMaxAmmo());
				}
			}

			PlayerCharacter->Server_PickupItem_Implementation(SpawnedItem);

			for (TSubclassOf<class ABaseItem> SatteliteItemClass : ItemsList[ItemNumber].SatelliteItems)
			{
				SpawnInfo = FActorSpawnParameters();
				ABaseItem* SatelliteItem = GetWorld()->SpawnActor<ABaseItem>(
					SatteliteItemClass,
					PlayerCharacter->GetTransform().GetLocation(),
					FRotator(0, 0, 0),
					SpawnInfo);

				if (SatelliteItem)
				{
					PlayerCharacter->Server_PickupItem_Implementation(SatelliteItem);
				}
			}
		}
	}
}

void ABRGameMode::UpdateGameStartTimer()
{
	GameStartTimer--;
	GetGameState<ABRGameState>()->SetGameStartTimer(GameStartTimer);

	if (GameStartTimer <= 0)
	{
		StartGame();
	}
}

void ABRGameMode::LaunchGameStartTimer()
{
	GetWorld()->GetTimerManager().SetTimer(StartCountdownTimerHandle, this, &ABRGameMode::UpdateGameStartTimer, 1, true, 1);

	int EarliestStartTimeInt = USMPFunctions::TimecodeToSeconds(EarliestStartTime);
	int LatestStartTimeInt = USMPFunctions::TimecodeToSeconds(LatestStartTime);

	int WeatherWarpTime = StartGameDelay - 1;
	int NextStartTime = EarliestStartTimeInt + UKismetMathLibrary::RandomInteger(LatestStartTimeInt - EarliestStartTimeInt);
	MatchStartTime = USMPFunctions::SecondsToTimecode(NextStartTime);
	if (IsValid(WeatherActor))
	{
		WeatherActor->SetTimeOfDay(MatchStartTime, WeatherWarpTime, (NextStartTime - WeatherActor->GetCurrentTime()) < NEXT_START_TIME_MIN_DELTA);
	}

	GetGameState<ABRGameState>()->SetMatchState(EMatchState::Starting);
}

void ABRGameMode::StartGame()
{
	GetWorld()->GetTimerManager().ClearTimer(StartCountdownTimerHandle);
	TArray<AActor*> AllPlayerStarts;
	if (IsValid(PlayerStartPIE))
	{
		AllPlayerStarts.Add(PlayerStartPIE);
	}
	else
	{
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), AllPlayerStarts);
	}

	if (AllPlayerStarts.Num() == 0 || GameState->PlayerArray.Num() < MinPlayersToStart)
	{
		GameStartTimer = StartGameDelay;
		GetGameState<ABRGameState>()->SetGameStartTimer(GameStartTimer);
		GetGameState<ABRGameState>()->SetMatchState(EMatchState::InLobby);
		return;
	}

	Super::StartGame();

	// Use every start once before reusing any of them, including the single PIE start.
	TArray<AActor*> AvailableStarts;
	for (TActorIterator<ABRPlayerController> PlayerItr(GetWorld()); PlayerItr; ++PlayerItr)
	{
		ABRPlayerController* BRPlayerController = *PlayerItr;
		if (AvailableStarts.Num() == 0)
		{
			AvailableStarts = AllPlayerStarts;
		}
		const int StartIndex = UKismetMathLibrary::RandomInteger(AvailableStarts.Num());
		const FTransform SpawnTransform = AvailableStarts[StartIndex]->GetActorTransform();
		AvailableStarts.RemoveAtSwap(StartIndex);

		APlayerCharacter* NewCharacter = Cast<APlayerCharacter>(RespawnAsPawn(BRPlayerController, PlayerCharacterClass, SpawnTransform, false));
		if (!IsValid(NewCharacter))
		{
			continue;
		}

		AliveCharacters.Add(NewCharacter);
		GrantStartingItems(NewCharacter);
		BRPlayerController->Possess(NewCharacter);
		BRPlayerController->ClientSetRotation(SpawnTransform.Rotator());
	}

	if (AliveCharacters.Num() < MinPlayersToStart)
	{
		RestartGame();
		return;
	}
	GetGameState<ABRGameState>()->SetPlayersAliveCount(AliveCharacters.Num());

	for (AItemSpawner* ItemSpawner : ItemSpawners)
	{
		if (IsValid(ItemSpawner))
		{
			ItemSpawner->SpawnItems();
		}
	}

	if (UseZoneCircle && IsValid(ZoneActor))
	{
		const int Duration = ZoneActor->GetTimeToFullyShrink();
		if (IsValid(WeatherActor) && Duration > 0)
		{
			WeatherActor->AddTime(GameTimePass, Duration);
		}
		ZoneActor->Start();
	}
	else if (!UseZoneCircle && IsValid(BlowoutActor))
	{
		const int Duration = BlowoutActor->GetTimeTillTheEnd();
		if (IsValid(WeatherActor) && Duration > 0)
		{
			WeatherActor->AddTime(GameTimePass, Duration);
		}
		BlowoutActor->Start(MatchStartTime, GameTimePass);
	}
}

void ABRGameMode::StopGame()
{
	GetWorld()->GetTimerManager().ClearTimer(StartCountdownTimerHandle);
	GetWorld()->GetTimerManager().ClearTimer(AfterGameTimerHandle);
	if (UseZoneCircle && IsValid(ZoneActor))
	{
		ZoneActor->Stop();
	}
	else if (!UseZoneCircle && IsValid(BlowoutActor))
	{
		BlowoutActor->Stop();
	}

	Super::StopGame();
}

void ABRGameMode::RestartGame()
{
	// Super calls our StopGame, clearing the countdown and pending restart.
	Super::RestartGame();

	AliveCharacters.Empty();
	GetGameState<ABRGameState>()->SetPlayersAliveCount(0);
	if (UseZoneCircle && IsValid(ZoneActor))
	{
		ZoneActor->Reset();
	}
	else if (!UseZoneCircle && IsValid(BlowoutActor))
	{
		BlowoutActor->Reset();
	}
	GameStartTimer = StartGameDelay;
	GetGameState<ABRGameState>()->SetGameStartTimer(GameStartTimer);

	// Spawning spectators and destroying characters
	for (TActorIterator<APlayerCharacter> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		APlayerCharacter* PlayerCharacter = *ActorItr;

		if (!PlayerCharacter->GetIsDead())
		{
			if (ABRPlayerController* BRPlayerController = Cast<ABRPlayerController>(PlayerCharacter->GetController())) {
				RespawnAsPawn(BRPlayerController, PlayerSpectatorClass, PlayerCharacter->GetCameraTransform());
			}
		}

		PlayerCharacter->Destroy();
	}

	// Destroying dead bodies
	for (TActorIterator<ADeadBodyBackpack> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		ActorItr->Destroy();
	}

	// Destroying safe zones
	for (TActorIterator<ABRSafeZoneActor> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		ActorItr->Destroy();
	}

	// Destroying items
	for (TActorIterator<ABaseItem> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		ActorItr->Destroy();
	}

	if (GameState->PlayerArray.Num() >= MinPlayersToStart)
	{
		LaunchGameStartTimer();
	}
}

void ABRGameMode::OnPlayerCharacterDied(APlayerCharacter* PlayerCharacter, AController* Controller, AController* InstigatedBy, AActor* DamageCauser, ADeadBodyBackpack* DeadBodyBackpack)
{
	Super::OnPlayerCharacterDied(PlayerCharacter, Controller, InstigatedBy, DamageCauser, DeadBodyBackpack);

	if (GetGameState<ABRGameState>()->GetMatchState() == EMatchState::Ongoing && AliveCharacters.Remove(PlayerCharacter) > 0)
	{
		if (ABRPlayerController* BRPlayerController = Cast<ABRPlayerController>(Controller))
		{
			RespawnAsPawn(BRPlayerController, PlayerSpectatorClass, PlayerCharacter->GetCameraTransform());
		}
		UpdateSurvivors();
	}
}
