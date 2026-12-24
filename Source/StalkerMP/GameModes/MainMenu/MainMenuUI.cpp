// Fill out your copyright notice in the Description page of Project Settings.

#include "MainMenuUI.h"

#include "StalkerMP/StalkerMPGameInstance.h"
#include "StalkerMP/GameModes/MainMenu/MainMenuPlayerController.h"


FString UMainMenuUI::GetGameVersion()
{
	return UStalkerMPGameInstance::GetGameVersion();
}

void UMainMenuUI::OpenServerBrowser()
{
	if (AMainMenuPlayerController* Controller = GetOwningPlayer<AMainMenuPlayerController>())
	{
		Controller->ShowServerBrowser();
	}
}

void UMainMenuUI::OpenSettings()
{
	if (AMainMenuPlayerController* Controller = GetOwningPlayer<AMainMenuPlayerController>())
	{
		Controller->ShowSettingsUI(true);
	}
}

void UMainMenuUI::QuitGame()
{
	if (AMainMenuPlayerController* Controller = GetOwningPlayer<AMainMenuPlayerController>())
	{
		Controller->QuitToDesktop();
	}
}
