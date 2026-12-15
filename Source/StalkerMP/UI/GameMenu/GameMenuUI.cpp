// Fill out your copyright notice in the Description page of Project Settings.

#include "GameMenuUI.h"

#include "StalkerMP/StalkerMPGameInstance.h"
#include "StalkerMP/GameModes/BasePlayerController.h"


// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

FString UGameMenuUI::GetGameVersion()
{
	return UStalkerMPGameInstance::GetGameVersion();
}

void UGameMenuUI::Resume()
{
	if (IsValid(PlayerController))
	{
		PlayerController->ShowGameMenuUI(false);
	}
}

void UGameMenuUI::OpenSettings()
{
	if (IsValid(PlayerController))
	{
		PlayerController->ShowSettingsUI(true);
	}
}

void UGameMenuUI::ExitToMainMenu()
{
	if (IsValid(PlayerController))
	{
		PlayerController->ExitToMainMenu();
	}
}

void UGameMenuUI::QuitToDesktop()
{
	if (IsValid(PlayerController))
	{
		PlayerController->QuitToDesktop();
	}
}
