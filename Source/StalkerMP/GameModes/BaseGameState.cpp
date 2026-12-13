// Fill out your copyright notice in the Description page of Project Settings.

#include "BaseGameState.h"

#include "StalkerMP/StalkerMP.h"

#include "Net/UnrealNetwork.h"


void ABaseGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ABaseGameState, JoinedPlayersCount);
}

void ABaseGameState::SetJoinedPlayersCount(int NewCount)
{
	if (!HasAuthority())
	{
		return;
	}

	JoinedPlayersCount = NewCount;
	UE_LOG(LogStalkerNetwork, Log, TEXT("Authority players=%d"), JoinedPlayersCount);
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_JoinedPlayersCount();
	}
}

void ABaseGameState::OnRep_JoinedPlayersCount()
{
	if (!HasAuthority())
	{
		UE_LOG(LogStalkerNetwork, Log, TEXT("Replicated players=%d"), JoinedPlayersCount);
	}
}
