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
	GetOwningPlayer<AMainMenuPlayerController>()->ShowServerBrowser();
}

void UMainMenuUI::OpenSettings()
{
	GetOwningPlayer<AMainMenuPlayerController>()->ShowSettingsUI(true);
}

void UMainMenuUI::QuitGame()
{
	GetOwningPlayer<AMainMenuPlayerController>()->QuitToDesktop();
}
