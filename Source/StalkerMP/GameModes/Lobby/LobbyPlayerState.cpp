// Fill out your copyright notice in the Description page of Project Settings.

#include "LobbyPlayerState.h"

#include "StalkerMP/GameModes/Lobby/LobbyGameMode.h"
#include "StalkerMP/GameModes/Lobby/LobbyPlayerController.h"

#include "Net/UnrealNetwork.h"
#include "Engine/World.h"


void ALobbyPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ALobbyPlayerState, IsReady);
}

void ALobbyPlayerState::ToggleReady()
{
	if (!HasAuthority())
	{
		Server_ToggleReady();
		return;
	}

	IsReady = !IsReady;
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_IsReady();
	}

	if (IsReady)
	{
		if (ALobbyGameMode* LobbyGameMode = GetWorld()->GetAuthGameMode<ALobbyGameMode>())
		{
			LobbyGameMode->OnPlayerReady(this);
		}
	}
}

void ALobbyPlayerState::OnRep_IsReady()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ALobbyPlayerController* LobbyController = Cast<ALobbyPlayerController>(It->Get());
		if (LobbyController && LobbyController->IsLocalController())
		{
			LobbyController->RefreshLobbyUI();
		}
	}
}

void ALobbyPlayerState::Server_ToggleReady_Implementation()
{
	ToggleReady();
}

bool ALobbyPlayerState::Server_ToggleReady_Validate()
{
	return true;
}
