// Fill out your copyright notice in the Description page of Project Settings.

#include "BaseGameState.h"

#include "StalkerMP/StalkerMP.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/GameModes/BasePlayerState.h"

#include "Engine/World.h"
#include "Net/UnrealNetwork.h"


void ABaseGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ABaseGameState, MatchState);
	DOREPLIFETIME(ABaseGameState, JoinedPlayersCount);
}

void ABaseGameState::BeginPlay()
{
	Super::BeginPlay();

	// A client controller may already have initialized its HUD before the game state arrived.
	if (GetNetMode() != NM_DedicatedServer)
	{
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			ABasePlayerController* LocalPlayer = Cast<ABasePlayerController>(It->Get());
			if (IsValid(LocalPlayer) && LocalPlayer->IsLocalController() && LocalPlayer->HasActorBegunPlay() && !LocalPlayers.Contains(LocalPlayer))
			{
				AddLocalPlayer(LocalPlayer);
			}
		}
	}
}

void ABaseGameState::AddPlayerState(APlayerState* PlayerState)
{
	Super::AddPlayerState(PlayerState);

	if (ABasePlayerState* BasePlayerState = Cast<ABasePlayerState>(PlayerState))
	{
		BasePlayerState->SetGameState(this);
	}
}

void ABaseGameState::OnPlayerStateUpdated(ABasePlayerState* PlayerState)
{
	// Do nothing
}

void ABaseGameState::AddLocalPlayer(ABasePlayerController* LocalPlayer)
{
	if (IsValid(LocalPlayer))
	{
		LocalPlayers.AddUnique(LocalPlayer);
		LocalPlayer->OnMatchStateUpdated(MatchState);
	}
}

void ABaseGameState::SetMatchState(EMatchState NewMatchState)
{
	if (!HasAuthority())
	{
		return;
	}

	UE_LOG(LogStalkerGameMode, Log, TEXT("Match state %s -> %s"),
		*UEnum::GetValueAsString(MatchState), *UEnum::GetValueAsString(NewMatchState));
	MatchState = NewMatchState;
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_MatchState();
	}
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

void ABaseGameState::OnRep_MatchState()
{
	if (!HasAuthority())
	{
		UE_LOG(LogStalkerNetwork, Log, TEXT("Replicated match=%s"), *UEnum::GetValueAsString(MatchState));
	}
	for (ABasePlayerController* LocalPlayer : LocalPlayers)
	{
		if (IsValid(LocalPlayer))
		{
			LocalPlayer->OnMatchStateUpdated(MatchState);
		}
	}
}

void ABaseGameState::OnRep_JoinedPlayersCount()
{
	if (!HasAuthority())
	{
		UE_LOG(LogStalkerNetwork, Log, TEXT("Replicated players=%d"), JoinedPlayersCount);
	}
	LocalPlayers.RemoveAll([](ABasePlayerController* LocalPlayer) { return !IsValid(LocalPlayer); });
}
