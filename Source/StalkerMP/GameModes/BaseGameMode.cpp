// Fill out your copyright notice in the Description page of Project Settings.

#include "BaseGameMode.h"

#include "StalkerMP/StalkerMP.h"
#include "StalkerMP/StalkerMPGameInstance.h"
#include "StalkerMP/DataClasses/BaseLevelDataActor.h"
#include "StalkerMP/GameModes/BaseGameSession.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/GameModes/BaseGameState.h"
#include "StalkerMP/GameModes/BasePlayerState.h"
#include "StalkerMP/Pawns/Spectator/Spectator.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/Items/BulletProjectile.h"
#include "StalkerMP/Levels/WeatherActor.h"

#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Engine/PlayerStartPIE.h"
#include "EngineUtils.h"


ABaseGameMode::ABaseGameMode()
{
	bUseSeamlessTravel = true;
	bPauseable = false;
}

// Called when the game starts or when spawned
void ABaseGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (GetNetMode() != NM_Standalone)
	{
		if (UStalkerMPGameInstance* Instance = GetGameInstance<UStalkerMPGameInstance>())
		{
			Instance->UpdateSession(GetGameModeName(), UGameplayStatics::GetCurrentLevelName(GetWorld(), true));
		}
	}

	for (TActorIterator<APlayerStartPIE> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		PlayerStartPIE = *ActorItr;

		break;
	}

	for (TActorIterator<AWeatherActor> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		WeatherActor = *ActorItr;
		break;
	}

	OnPlayerCharacterDiedDelegate.BindUFunction(this, "OnPlayerCharacterDied");
	APlayerCharacter::OnPlayerCharacterDiedDelegate.AddUnique(OnPlayerCharacterDiedDelegate);
	OnGamemodeLevelLoadedDelegate.BindUFunction(this, "OnGamemodeLevelLoaded");
	ABaseLevelDataActor::GamemodeLevelLoadedDelegate.AddUnique(OnGamemodeLevelLoadedDelegate);

	FString GamemodeLevelName = UGameplayStatics::GetCurrentLevelName(GetWorld(), true) + "_" + GetGameModeName();
	UE_LOG(LogStalkerGameMode, Log, TEXT("Loading sublevel=%s"), *GamemodeLevelName);
	UGameplayStatics::LoadStreamLevel(GetWorld(), FName(*GamemodeLevelName), true, true, FLatentActionInfo());
}

void ABaseGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	APlayerCharacter::OnPlayerCharacterDiedDelegate.Remove(OnPlayerCharacterDiedDelegate);
	ABaseLevelDataActor::GamemodeLevelLoadedDelegate.Remove(OnGamemodeLevelLoadedDelegate);
}

void ABaseGameMode::HandleStartingNewPlayer_Implementation(APlayerController* PlayerController)
{
	if (ABaseGameState* BaseGameState = GetGameState<ABaseGameState>())
	{
		BaseGameState->SetJoinedPlayersCount(BaseGameState->PlayerArray.Num());
	}
}

void ABaseGameMode::Logout(AController* Exiting)
{
	if (!Exiting)
	{
		return;
	}

	Super::Logout(Exiting);

	ABasePlayerController* PlayerController = Cast<ABasePlayerController>(Exiting);
	ABaseGameState* BaseGameState = GetGameState<ABaseGameState>();
	if (PlayerController && BaseGameState)
	{
		if (ABasePlayerState* ExitingState = PlayerController->GetPlayerState<ABasePlayerState>())
		{
			BaseGameState->RemovePlayerState(ExitingState);
		}
		BaseGameState->SetJoinedPlayersCount(BaseGameState->PlayerArray.Num());
	}
}

APawn* ABaseGameMode::RespawnAsPawn(ABasePlayerController* PlayerController, TSubclassOf<APawn> PawnClass, FTransform SpawnTransform, bool AutoPossess, bool DestroyOldPawn)
{
	if (!IsValid(PlayerController) || !PawnClass)
	{
		return nullptr;
	}

	if (DestroyOldPawn && PlayerController->GetPawn())
	{
		PlayerController->GetPawn()->Destroy();
	}

	FActorSpawnParameters SpawnInfo = FActorSpawnParameters();
	APawn* Pawn = GetWorld()->SpawnActor<APawn>(
		PawnClass, SpawnTransform.GetLocation(), FRotator(0, SpawnTransform.Rotator().Yaw, 0), SpawnInfo);

	if (AutoPossess && IsValid(Pawn))
	{
		PlayerController->Possess(Pawn);
		PlayerController->ClientSetRotation(SpawnTransform.Rotator());
	}
	if (!IsValid(Pawn))
	{
		UE_LOG(LogStalkerPlayer, Warning, TEXT("Failed to spawn %s for %s"), *GetNameSafe(PawnClass.Get()), *GetNameSafe(PlayerController));
	}
	else
	{
		UE_LOG(LogStalkerPlayer, Log, TEXT("Spawned pawn=%s controller=%s"), *Pawn->GetName(), *PlayerController->GetName());
	}

	return Pawn;
}

void ABaseGameMode::OnGamemodeLevelLoaded()
{
	ABaseLevelDataActor::GamemodeLevelLoadedDelegate.Remove(OnGamemodeLevelLoadedDelegate);
	UE_LOG(LogStalkerGameMode, Log, TEXT("Sublevel loaded map=%s mode=%s"),
		*UGameplayStatics::GetCurrentLevelName(GetWorld(), true), *GetGameModeName());
}

FString ABaseGameMode::GetGameModeName()
{
	return "None";
}

void ABaseGameMode::StartGame()
{
	for (APlayerState* PlayerState : GetGameState<ABaseGameState>()->PlayerArray)
	{
		if (ABasePlayerState* BasePlayerState = Cast<ABasePlayerState>(PlayerState))
		{
			BasePlayerState->KillCount = 0;
			BasePlayerState->DeathCount = 0;
		}
	}

	// Destroying spectators
	for (TActorIterator<ASpectator> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		ActorItr->Destroy();
	}

	GetGameState<ABaseGameState>()->SetMatchState(EMatchState::Ongoing);
}

void ABaseGameMode::StopGame()
{
	GetGameState<ABaseGameState>()->SetMatchState(EMatchState::Ended);

	// Destroying bullets
	for (TActorIterator<ABulletProjectile> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		ActorItr->Destroy();
	}
}

void ABaseGameMode::RestartGame()
{
	StopGame();
	GetGameState<ABaseGameState>()->SetMatchState(EMatchState::InLobby);
}

void ABaseGameMode::OnPlayerCharacterDied(APlayerCharacter* PlayerCharacter, AController* Controller, AController* InstigatedBy, AActor* DamageCauser, ADeadBodyBackpack* DeadBodyBackpack)
{
	if (InstigatedBy && InstigatedBy != Controller)
	{
		if (ABasePlayerState* KillerState = InstigatedBy->GetPlayerState<ABasePlayerState>())
		{
			++KillerState->KillCount;
		}
	}
	if (Controller)
	{
		if (ABasePlayerState* VictimState = Controller->GetPlayerState<ABasePlayerState>())
		{
			++VictimState->DeathCount;
		}
	}
}
