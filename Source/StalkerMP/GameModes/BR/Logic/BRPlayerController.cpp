// Fill out your copyright notice in the Description page of Project Settings.

#include "BRPlayerController.h"

#include "StalkerMP/GameModes/BR/UI/BRGameStartingUI.h"
#include "StalkerMP/GameModes/BR/UI/BRGameUI.h"
#include "StalkerMP/GameModes/BR/UI/BRGameEndedUI.h"
#include "StalkerMP/StalkerMPGameInstance.h"


void ABRPlayerController::PawnLeavingGame()
{
	// BRGameMode::Logout removes the pawn from AliveCharacters before destroying it.
}

void ABRPlayerController::UpdateGameStartTimer(int NewTimer)
{
	if (UBRGameStartingUI* Widget = Cast<UBRGameStartingUI>(CustomGameStartingUI))
	{
		Widget->UpdateGameStartTimer(NewTimer);
	}
}

void ABRPlayerController::UpdateJoinedPlayersCount(int NewCount, int MinPlayersToStart)
{
	if (UBRGameStartingUI* Widget = Cast<UBRGameStartingUI>(CustomGameStartingUI))
	{
		Widget->UpdateJoinedPlayersCount(NewCount, MinPlayersToStart);
	}
}

void ABRPlayerController::UpdatePlayersAliveCount(int NewCount)
{
	if (UBRGameUI* Widget = Cast<UBRGameUI>(CustomGameUI))
	{
		Widget->UpdatePlayersAliveCount(NewCount);
	}
}
