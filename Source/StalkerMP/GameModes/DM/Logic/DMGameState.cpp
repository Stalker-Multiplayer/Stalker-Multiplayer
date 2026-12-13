// Fill out your copyright notice in the Description page of Project Settings.

#include "DMGameState.h"

#include "StalkerMP/GameModes/DM/Logic/DMPlayerController.h"
#include "StalkerMP/GameModes/DM/Logic/DMPlayerState.h"

#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"

void ADMGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ADMGameState, GameStartTimer);
	DOREPLIFETIME(ADMGameState, MinPlayersToStart);
	DOREPLIFETIME(ADMGameState, TimeLeft);
	DOREPLIFETIME(ADMGameState, ScoreLimit);
}

void ADMGameState::OnRep_JoinedPlayersCount()
{
	Super::OnRep_JoinedPlayersCount();

	OnRep_MinPlayersToStart();
}

void ADMGameState::OnRep_GameStartTimer()
{
	for (ABasePlayerController* LocalPlayer : LocalPlayers)
	{
		if (ADMPlayerController* Controller = Cast<ADMPlayerController>(LocalPlayer))
		{
			Controller->UpdateGameStartTimer(GameStartTimer);
		}
	}
}

void ADMGameState::OnRep_MinPlayersToStart()
{
	for (ABasePlayerController* LocalPlayer : LocalPlayers)
	{
		if (ADMPlayerController* Controller = Cast<ADMPlayerController>(LocalPlayer))
		{
			Controller->UpdateJoinedPlayersCount(JoinedPlayersCount, MinPlayersToStart);
		}
	}
}

void ADMGameState::OnRep_TimeLeft()
{
	for (ABasePlayerController* LocalPlayer : LocalPlayers)
	{
		if (ADMPlayerController* Controller = Cast<ADMPlayerController>(LocalPlayer))
		{
			Controller->UpdateTimeLeft(TimeLeft);
		}
	}
}

void ADMGameState::OnRep_ScoreLimit()
{
	for (ABasePlayerController* LocalPlayer : LocalPlayers)
	{
		if (ADMPlayerController* Controller = Cast<ADMPlayerController>(LocalPlayer))
		{
			Controller->UpdateScoreLimit(ScoreLimit);
		}
	}
}

void ADMGameState::AddLocalPlayer(ABasePlayerController* LocalPlayer)
{
	Super::AddLocalPlayer(LocalPlayer);
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	OnRep_MinPlayersToStart();
	OnRep_GameStartTimer();
	OnRep_TimeLeft();
	OnRep_ScoreLimit();
	SortPlayersByKills();
}

void ADMGameState::AddPlayerState(APlayerState* PlayerState)
{
	if (GetNetMode() != NM_DedicatedServer)
	{
		if (ADMPlayerState* DMPlayerState = Cast<ADMPlayerState>(PlayerState))
		{
			SortedPlayers.AddUnique(DMPlayerState);
		}
	}

	Super::AddPlayerState(PlayerState);

	if (GetNetMode() != NM_DedicatedServer && Cast<ADMPlayerState>(PlayerState))
	{
		SortPlayersByKills();
	}
}

void ADMGameState::RemovePlayerState(APlayerState* PlayerState)
{
	Super::RemovePlayerState(PlayerState);

	if (GetNetMode() != NM_DedicatedServer)
	{
		SortedPlayers.Remove(Cast<ADMPlayerState>(PlayerState));
		SortPlayersByKills();
	}
}

void ADMGameState::OnPlayerStateUpdated(ABasePlayerState* PlayerState)
{
	SortPlayersByKills();
}

void ADMGameState::SortPlayersByKills()
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	SortedPlayers.RemoveAll([](ADMPlayerState* Player) { return !IsValid(Player); });
	SortedPlayers.Sort([](const ADMPlayerState& l, const ADMPlayerState& r) { return l.KillCount > r.KillCount; });

	for (ABasePlayerController* LocalPlayer : LocalPlayers)
	{
		if (ADMPlayerController* Controller = Cast<ADMPlayerController>(LocalPlayer))
		{
			Controller->UpdatePlayersRanks(SortedPlayers);
		}
	}
}

void ADMGameState::SetGameStartTimer(int NewValue)
{
	if (!HasAuthority())
	{
		return;
	}

	GameStartTimer = NewValue;
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_GameStartTimer();
	}
}

void ADMGameState::SetMinPlayersToStart(int NewValue)
{
	if (!HasAuthority())
	{
		return;
	}

	MinPlayersToStart = NewValue;
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_MinPlayersToStart();
	}
}

void ADMGameState::SetTimeLeft(int NewValue)
{
	if (!HasAuthority())
	{
		return;
	}

	TimeLeft = NewValue;
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_TimeLeft();
	}
}

void ADMGameState::SetScoreLimit(int NewValue)
{
	if (!HasAuthority())
	{
		return;
	}

	ScoreLimit = NewValue;
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_ScoreLimit();
	}
}
