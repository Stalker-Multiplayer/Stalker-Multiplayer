// Fill out your copyright notice in the Description page of Project Settings.

#include "BRGameState.h"

#include "StalkerMP/GameModes/BR/Logic/BRPlayerController.h"

#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"



void ABRGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ABRGameState, GameStartTimer);
	DOREPLIFETIME(ABRGameState, MinPlayersToStart);
	DOREPLIFETIME(ABRGameState, PlayersAliveCount);
}

void ABRGameState::OnRep_JoinedPlayersCount()
{
	Super::OnRep_JoinedPlayersCount();

	OnRep_MinPlayersToStart();
}

void ABRGameState::OnRep_GameStartTimer()
{
	for (ABasePlayerController* LocalPlayer : LocalPlayers)
	{
		if (ABRPlayerController* Controller = Cast<ABRPlayerController>(LocalPlayer))
		{
			Controller->UpdateGameStartTimer(GameStartTimer);
		}
	}
}

void ABRGameState::OnRep_MinPlayersToStart()
{
	for (ABasePlayerController* LocalPlayer : LocalPlayers)
	{
		if (ABRPlayerController* Controller = Cast<ABRPlayerController>(LocalPlayer))
		{
			Controller->UpdateJoinedPlayersCount(JoinedPlayersCount, MinPlayersToStart);
		}
	}
}

void ABRGameState::OnRep_PlayersAliveCount()
{
	for (ABasePlayerController* LocalPlayer : LocalPlayers)
	{
		if (ABRPlayerController* Controller = Cast<ABRPlayerController>(LocalPlayer))
		{
			Controller->UpdatePlayersAliveCount(PlayersAliveCount);
		}
	}
}

void ABRGameState::AddLocalPlayer(ABasePlayerController* LocalPlayer)
{
	Super::AddLocalPlayer(LocalPlayer);
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	OnRep_MinPlayersToStart();
	OnRep_GameStartTimer();
	OnRep_PlayersAliveCount();
}

void ABRGameState::SetGameStartTimer(int NewValue)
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

void ABRGameState::SetMinPlayersToStart(int NewValue)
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

void ABRGameState::SetPlayersAliveCount(int NewValue)
{
	if (!HasAuthority())
	{
		return;
	}

	PlayersAliveCount = NewValue;
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_PlayersAliveCount();
	}
}
