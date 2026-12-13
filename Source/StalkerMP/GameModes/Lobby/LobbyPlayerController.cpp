// Fill out your copyright notice in the Description page of Project Settings.

#include "LobbyPlayerController.h"

#include "StalkerMP/GameModes/Lobby/LobbyUI.h"
#include "StalkerMP/GameModes/Lobby/LobbyGameState.h"
#include "StalkerMP/GameModes/Lobby/LobbyPlayerState.h"
#include "StalkerMP/UI/LoadingUI.h"

#include "Engine/Public/TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"


// Called when the game starts or when spawned
void ALobbyPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController())
	{
		ConsoleCommand("t.MaxFPS 60");

		LobbyUI = LobbyUIClass ? CreateWidget<ULobbyUI>(this, LobbyUIClass) : nullptr;
		if (LobbyUI)
		{
			LobbyUI->AddToViewport(LOBBY_UI_ZORDER);
			UpdateMouseControl();
			RefreshLobbyUI();
		}

		UGameplayStatics::PlaySound2D(GetWorld(), BackgroundAudio, 1);
		PlayRandomGuitarTrack();
	}
}

void ALobbyPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetTimerManager().ClearAllTimersForObject(this);

	if (LobbyUI)
	{
		LobbyUI->RemoveFromParent();
		LobbyUI = nullptr;
	}
	if (LoadingUI)
	{
		LoadingUI->RemoveFromParent();
		LoadingUI = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void ALobbyPlayerController::UpdateMouseControl()
{
	SetMouseVisible(LobbyUI || IsAnyMenuVisible());
}

void ALobbyPlayerController::RefreshLobbyUI()
{
	if (!LobbyUI)
	{
		return;
	}

	if (ALobbyGameState* LobbyGameState = GetWorld()->GetGameState<ALobbyGameState>())
	{
		GetWorldTimerManager().ClearTimer(LobbyRegistrationTimer);
		LobbyGameState->SetLobbyUI(LobbyUI);
	}
	else if (!HasAuthority() && !GetWorld()->GetGameState())
	{
		GetWorldTimerManager().SetTimer(LobbyRegistrationTimer, this, &ALobbyPlayerController::RefreshLobbyUI, 0.1f, false);
	}
}

void ALobbyPlayerController::WaitToPlayGuitar()
{
	int WaitTime = MinMaxGuitarDelay.X + UKismetMathLibrary::RandomInteger(MinMaxGuitarDelay.Y - MinMaxGuitarDelay.X);
	GetWorld()->GetTimerManager().SetTimer(GuitarTimerHandle, this, &ALobbyPlayerController::PlayRandomGuitarTrack, WaitTime, false);
}

void ALobbyPlayerController::PlayRandomGuitarTrack()
{
	if (GuitarTracks.Num() == 0)
	{
		return;
	}

	USoundBase* Track = GuitarTracks[UKismetMathLibrary::RandomInteger(GuitarTracks.Num())];
	if (UAudioComponent* GuitarTrack = UGameplayStatics::SpawnSound2D(GetWorld(), Track, 1))
	{
		GuitarTrack->OnAudioFinished.AddDynamic(this, &ALobbyPlayerController::WaitToPlayGuitar);
	}
}

void ALobbyPlayerController::Server_ToggleReady_Implementation()
{
	if (ALobbyPlayerState* LobbyPlayerState = GetPlayerState<ALobbyPlayerState>())
	{
		LobbyPlayerState->ToggleReady();
	}
}

bool ALobbyPlayerController::Server_ToggleReady_Validate()
{
	return true;
}

void ALobbyPlayerController::Client_NotifyLoading_Implementation()
{
	if (LobbyUI)
	{
		LobbyUI->RemoveFromParent();
		LobbyUI = nullptr;
	}

	UpdateMouseControl();
	LoadingUI = LoadingUIClass ? CreateWidget<ULoadingUI>(this, LoadingUIClass) : nullptr;
	if (LoadingUI)
	{
		LoadingUI->AddToViewport(LOADING_UI_ZORDER);
	}
}

void ALobbyPlayerController::ToggleReady()
{
	if (IsLocalController())
	{
		Server_ToggleReady();
	}
}
