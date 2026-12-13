// Fill out your copyright notice in the Description page of Project Settings.

#include "DMGameMode.h"

#include "StalkerMP/GameModes/DM/Logic/DMPlayerController.h"
#include "StalkerMP/GameModes/DM/Logic/DMGameState.h"
#include "StalkerMP/GameModes/DM/Logic/DMPlayerState.h"
#include "StalkerMP/Items/BaseItem.h"
#include "StalkerMP/Items/InventoryComponent.h"
#include "StalkerMP/Items/DeadBodyBackpack.h"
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


const FString ADMGameMode::MIN_PLAYERS_TO_START_SETTING_KEY = "DM_MinPlayersToStart";
const FString ADMGameMode::GAME_START_DELAY_SETTING_KEY = "DM_GameStartDelay";
const FString ADMGameMode::POST_FINISH_RESET_DELAY_SETTING_KEY = "DM_PostFinishResetDelay";
const FString ADMGameMode::TIME_LIMIT = "DM_TimeLimit";
const FString ADMGameMode::SCORE_LIMIT = "DM_ScoreLimit";
const FString ADMGameMode::RESPAWN_DELAY = "DM_RespawnDelay";
const FString ADMGameMode::DROPPED_ITEMS_REMOVE_DELAY = "DM_DroppedItemsRemoveDelay";
const FString ADMGameMode::EARLIEST_START_TIME_SETTING_KEY = "DM_EarliestPossibleTimeOfDayForMatchStart";
const FString ADMGameMode::LATEST_START_TIME_SETTING_KEY = "DM_LatestPossibleTimeOfDayForMatchStart";
const FString ADMGameMode::GAME_TIME_PASS_SETTING_KEY = "DM_TimeOfDayPassDuringMatch";


// Called when the game starts or when spawned
void ADMGameMode::BeginPlay()
{
	Super::BeginPlay();

	OnItemPickedUpDelegate.BindUFunction(this, "OnItemPickedUp");
	UInventoryComponent::OnItemPickedUpDelegate.AddUnique(OnItemPickedUpDelegate);
	OnItemDroppedDelegate.BindUFunction(this, "OnItemDropped");
	UInventoryComponent::OnItemDroppedDelegate.AddUnique(OnItemDroppedDelegate);
}

void ADMGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	UInventoryComponent::OnItemPickedUpDelegate.Remove(OnItemPickedUpDelegate);
	UInventoryComponent::OnItemDroppedDelegate.Remove(OnItemDroppedDelegate);
}

void ADMGameMode::OnGamemodeLevelLoaded()
{
	Super::OnGamemodeLevelLoaded();

	MinPlayersToStart = GetGameInstance<UStalkerMPGameInstance>()->GetIntSettingValue(ESettingsType::Server, MIN_PLAYERS_TO_START_SETTING_KEY, MinPlayersToStart);
	StartGameDelay = GetGameInstance<UStalkerMPGameInstance>()->GetIntSettingValue(ESettingsType::Server, GAME_START_DELAY_SETTING_KEY, StartGameDelay);
	RestartGameDelay = GetGameInstance<UStalkerMPGameInstance>()->GetIntSettingValue(ESettingsType::Server, POST_FINISH_RESET_DELAY_SETTING_KEY, RestartGameDelay);
	TimeLimit = GetGameInstance<UStalkerMPGameInstance>()->GetIntSettingValue(ESettingsType::Server, TIME_LIMIT, TimeLimit);
	ScoreLimit = GetGameInstance<UStalkerMPGameInstance>()->GetIntSettingValue(ESettingsType::Server, SCORE_LIMIT, ScoreLimit);
	RespawnDelay = GetGameInstance<UStalkerMPGameInstance>()->GetIntSettingValue(ESettingsType::Server, RESPAWN_DELAY, RespawnDelay);
	DroppedItemsRemoveDelay = GetGameInstance<UStalkerMPGameInstance>()->GetIntSettingValue(ESettingsType::Server, DROPPED_ITEMS_REMOVE_DELAY, DroppedItemsRemoveDelay);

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

	GetGameState<ADMGameState>()->SetMinPlayersToStart(MinPlayersToStart);
	GetGameState<ADMGameState>()->SetScoreLimit(ScoreLimit);

	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), AllPlayerStarts);

	RestartGame();
}

FString ADMGameMode::GetGameModeName()
{
	return "DM";
}

void ADMGameMode::HandleStartingNewPlayer_Implementation(APlayerController* PlayerController)
{
	Super::HandleStartingNewPlayer_Implementation(PlayerController);

	ADMPlayerController* DMPlayerController = Cast<ADMPlayerController>(PlayerController);
	if (!DMPlayerController)
	{
		return;
	}

	ADMGameState* DMGameState = GetGameState<ADMGameState>();
	if (DMGameState->GetMatchState() == EMatchState::Ongoing)
	{
		RespawnPlayer(DMPlayerController);
		return;
	}

	FTransform SpawnTransform;
	if (IsValid(PlayerStartPIE))
	{
		SpawnTransform = PlayerStartPIE->GetActorTransform();
	}
	else if (AllPlayerStarts.Num() > 0)
	{
		AActor* PlayerStart = AllPlayerStarts[UKismetMathLibrary::RandomInteger(AllPlayerStarts.Num())];
		if (IsValid(PlayerStart))
		{
			SpawnTransform = PlayerStart->GetActorTransform();
		}
	}
	RespawnAsPawn(DMPlayerController, PlayerSpectatorClass, SpawnTransform);

	if (DMGameState->GetMatchState() == EMatchState::InLobby && DMGameState->PlayerArray.Num() >= MinPlayersToStart)
	{
		LaunchGameStartTimer();
	}
}

void ADMGameMode::Logout(AController* Exiting)
{
	if (!Exiting)
	{
		return;
	}

	Super::Logout(Exiting);

	if (FTimerHandle* RespawnTimer = Map_RespawnPlayerTimerHandles.Find(Exiting))
	{
		GetWorld()->GetTimerManager().ClearTimer(*RespawnTimer);
		Map_RespawnPlayerTimerHandles.Remove(Exiting);
	}

	if (IsValid(Exiting->GetPawn()))
	{
		Exiting->GetPawn()->Destroy();
	}

	ADMGameState* DMGameState = GetGameState<ADMGameState>();
	if (DMGameState->GetMatchState() == EMatchState::Starting && DMGameState->PlayerArray.Num() < MinPlayersToStart && IsValid(WeatherActor))
	{
		WeatherActor->Multicast_PauseChangingWeather();
	}

	if (DMGameState->PlayerArray.Num() == 0)
	{
		RestartGame();
		return;
	}

	if (DMGameState->PlayerArray.Num() < MinPlayersToStart)
	{
		if (DMGameState->GetMatchState() == EMatchState::Starting)
		{
			GetWorld()->GetTimerManager().ClearTimer(StartCountdownTimerHandle);
			GameStartTimer = StartGameDelay;
			DMGameState->SetGameStartTimer(GameStartTimer);
			DMGameState->SetMatchState(EMatchState::InLobby);
		}
		else if (DMGameState->GetMatchState() == EMatchState::Ongoing)
		{
			FinishMatch();
		}
	}
}

void ADMGameMode::GrantStartingItems(APlayerCharacter* PlayerCharacter)
{
	for (FDMItemsToGrantOnSpawnList ItemsToGrantOnSpawnList : ItemsToGrantOnSpawn)
	{
		TArray<FDMGrantableItem> ItemsList = ItemsToGrantOnSpawnList.ItemsList;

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

void ADMGameMode::UpdateGameStartTimer()
{
	GameStartTimer--;
	GetGameState<ADMGameState>()->SetGameStartTimer(GameStartTimer);

	if (GameStartTimer <= 0)
	{
		StartGame();
	}
}

void ADMGameMode::LaunchGameStartTimer()
{
	GetWorld()->GetTimerManager().SetTimer(StartCountdownTimerHandle, this, &ADMGameMode::UpdateGameStartTimer, 1, true, 1);

	int EarliestStartTimeInt = USMPFunctions::TimecodeToSeconds(EarliestStartTime);
	int LatestStartTimeInt = USMPFunctions::TimecodeToSeconds(LatestStartTime);

	int NextStartTime = EarliestStartTimeInt + UKismetMathLibrary::RandomInteger(LatestStartTimeInt - EarliestStartTimeInt);
	FTimecode Time = USMPFunctions::SecondsToTimecode(NextStartTime);
	if (IsValid(WeatherActor))
	{
		WeatherActor->SetTimeOfDay(Time, StartGameDelay, (NextStartTime - WeatherActor->GetCurrentTime()) < NEXT_START_TIME_MIN_DELTA);
	}

	GetGameState<ADMGameState>()->SetMatchState(EMatchState::Starting);
}

void ADMGameMode::UpdateGameTimer()
{
	TimeLeft--;
	GetGameState<ADMGameState>()->SetTimeLeft(TimeLeft);

	if (TimeLeft <= 0)
	{
		FinishMatch();
	}
}

void ADMGameMode::StartGame()
{
	GetWorld()->GetTimerManager().ClearTimer(StartCountdownTimerHandle);
	ADMGameState* DMGameState = GetGameState<ADMGameState>();
	if ((!IsValid(PlayerStartPIE) && AllPlayerStarts.Num() == 0) || DMGameState->PlayerArray.Num() < MinPlayersToStart)
	{
		GameStartTimer = StartGameDelay;
		DMGameState->SetGameStartTimer(GameStartTimer);
		DMGameState->SetMatchState(EMatchState::InLobby);
		return;
	}

	GameStartTimer = 0;
	TimeLeft = TimeLimit;
	DMGameState->SetGameStartTimer(GameStartTimer);
	DMGameState->SetTimeLeft(TimeLeft);
	Super::StartGame();
	if (GetNetMode() != NM_DedicatedServer)
	{
		// Super resets kills and deaths without replication notifications on the host.
		DMGameState->OnPlayerStateUpdated(nullptr);
	}

	for (TActorIterator<ADMPlayerController> PlayerItr(GetWorld()); PlayerItr; ++PlayerItr)
	{
		RespawnPlayer(*PlayerItr);
	}

	GetWorld()->GetTimerManager().SetTimer(GameTimerHandle, this, &ADMGameMode::UpdateGameTimer, 1, true, 1);
	if (IsValid(WeatherActor) && TimeLimit > 0)
	{
		WeatherActor->AddTime(GameTimePass, TimeLimit);
	}
}

void ADMGameMode::FinishMatch()
{
	StopGame();
	GetWorld()->GetTimerManager().SetTimer(AfterGameTimerHandle, this, &ADMGameMode::RestartGame, RestartGameDelay, false);
}

void ADMGameMode::StopGame()
{
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.ClearTimer(GameTimerHandle);
	Timers.ClearTimer(StartCountdownTimerHandle);
	Timers.ClearTimer(AfterGameTimerHandle);
	for (auto& Entry : Map_RespawnPlayerTimerHandles)
	{
		Timers.ClearTimer(Entry.Value);
	}
	Map_RespawnPlayerTimerHandles.Empty();

	Super::StopGame();
}

void ADMGameMode::RestartGame()
{
	// Super calls our StopGame, clearing all match and respawn timers.
	Super::RestartGame();

	GameStartTimer = StartGameDelay;
	TimeLeft = TimeLimit;
	GetGameState<ADMGameState>()->SetGameStartTimer(GameStartTimer);
	GetGameState<ADMGameState>()->SetTimeLeft(TimeLeft);

	// Spawning spectators and destroying characters
	for (TActorIterator<APlayerCharacter> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		APlayerCharacter* PlayerCharacter = *ActorItr;

		if (!PlayerCharacter->GetIsDead())
		{
			if (ADMPlayerController* DMPlayerController = Cast<ADMPlayerController>(PlayerCharacter->GetController())) {
				RespawnAsPawn(DMPlayerController, PlayerSpectatorClass, PlayerCharacter->GetCameraTransform());
			}
		}

		PlayerCharacter->Destroy();
	}

	// Destroying dead bodies
	for (TActorIterator<ADeadBodyBackpack> ActorItr(GetWorld()); ActorItr; ++ActorItr)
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

void ADMGameMode::RespawnPlayer(ADMPlayerController* PlayerController)
{
	if (!IsValid(PlayerController) || GetGameState<ADMGameState>()->GetMatchState() != EMatchState::Ongoing)
	{
		return;
	}

	if (FTimerHandle* RespawnTimer = Map_RespawnPlayerTimerHandles.Find(PlayerController))
	{
		GetWorld()->GetTimerManager().ClearTimer(*RespawnTimer);
		Map_RespawnPlayerTimerHandles.Remove(PlayerController);
	}

	AActor* PlayerStart = PlayerStartPIE;
	if (!IsValid(PlayerStart))
	{
		if (AllPlayerStarts.Num() == 0)
		{
			return;
		}
		PlayerStart = AllPlayerStarts[UKismetMathLibrary::RandomInteger(AllPlayerStarts.Num())];
		if (!IsValid(PlayerStart))
		{
			return;
		}
	}

	const FTransform SpawnTransform = PlayerStart->GetActorTransform();
	APlayerCharacter* NewCharacter = Cast<APlayerCharacter>(RespawnAsPawn(PlayerController, PlayerCharacterClass, SpawnTransform, false));
	if (!IsValid(NewCharacter))
	{
		return;
	}

	if (IsValid(PlayerController->GetPawn()))
	{
		PlayerController->GetPawn()->Destroy();
	}
	GrantStartingItems(NewCharacter);
	PlayerController->Possess(NewCharacter);
	PlayerController->ClientSetRotation(SpawnTransform.Rotator());
}

void ADMGameMode::OnPlayerCharacterDied(APlayerCharacter* PlayerCharacter, AController* Controller, AController* InstigatedBy, AActor* DamageCauser, ADeadBodyBackpack* DeadBodyBackpack)
{
	ADMGameState* DMGameState = GetGameState<ADMGameState>();
	if (DMGameState->GetMatchState() != EMatchState::Ongoing || !IsValid(PlayerCharacter))
	{
		return;
	}

	Super::OnPlayerCharacterDied(PlayerCharacter, Controller, InstigatedBy, DamageCauser, DeadBodyBackpack);

	ADMPlayerController* DMPlayerController = Cast<ADMPlayerController>(Controller);
	if (IsValid(DMPlayerController))
	{
		RespawnAsPawn(DMPlayerController, PlayerSpectatorClass, PlayerCharacter->GetCameraTransform());
	}

	const float EffectiveRespawnDelay = FMath::Max(0.01f, static_cast<float>(RespawnDelay));
	PlayerCharacter->SetLifeSpan(EffectiveRespawnDelay);
	if (IsValid(DeadBodyBackpack))
	{
		DeadBodyBackpack->SetLifeSpan(DroppedItemsRemoveDelay);
	}

	ADMPlayerState* KillerState = IsValid(InstigatedBy) ? InstigatedBy->GetPlayerState<ADMPlayerState>() : nullptr;
	if (GetNetMode() != NM_DedicatedServer)
	{
		DMGameState->OnPlayerStateUpdated(KillerState);
	}
	if (IsValid(KillerState) && KillerState->KillCount >= ScoreLimit)
	{
		FinishMatch();
		return;
	}

	if (IsValid(DMPlayerController))
	{
		FTimerDelegate TimerDelegate;
		TimerDelegate.BindUObject(this, &ADMGameMode::RespawnPlayer, DMPlayerController);
		FTimerHandle& RespawnTimer = Map_RespawnPlayerTimerHandles.FindOrAdd(DMPlayerController);
		GetWorld()->GetTimerManager().SetTimer(RespawnTimer, TimerDelegate, EffectiveRespawnDelay, false);
	}
}

void ADMGameMode::OnItemPickedUp(ABaseItem* PickedItem)
{
	PickedItem->SetLifeSpan(0);
}

void ADMGameMode::OnItemDropped(ABaseItem* DroppedItem)
{
	DroppedItem->SetLifeSpan(DroppedItemsRemoveDelay);
}
