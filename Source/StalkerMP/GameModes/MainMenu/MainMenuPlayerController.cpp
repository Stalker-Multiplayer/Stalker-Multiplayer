// Fill out your copyright notice in the Description page of Project Settings.

#include "MainMenuPlayerController.h"

#include "StalkerMP/GameModes/MainMenu/MainMenuUI.h"
#include "StalkerMP/GameModes/MainMenu/ServerBrowserUI.h"
#include "StalkerMP/UI/GameMenu/SettingsUI.h"
#include "StalkerMP/UI/LoadingUI.h"
#include "StalkerMP/StalkerMPGameInstance.h"

#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"



void AMainMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController())
	{
		if (MainMenuUIClass)
		{
			MainMenuUI = CreateWidget<UMainMenuUI>(this, MainMenuUIClass);
			if (IsValid(MainMenuUI))
			{
				MainMenuUI->AddToViewport(MAIN_MENU_ZORDER);
			}
		}

		if (ServerBrowserUIClass)
		{
			ServerBrowserUI = CreateWidget<UServerBrowserUI>(this, ServerBrowserUIClass);
			if (IsValid(ServerBrowserUI))
			{
				ServerBrowserUI->AddToViewport(SERVER_BROWSER_ZORDER);
			}
		}

		if (LoadingUIClass)
		{
			LoadingUI = CreateWidget<ULoadingUI>(this, LoadingUIClass);
			if (IsValid(LoadingUI))
			{
				LoadingUI->AddToViewport(LOADING_UI_ZORDER);
			}
		}

		ShowMainMenu();

		if (BackgroundAudio)
		{
			UGameplayStatics::PlaySound2D(GetWorld(), BackgroundAudio);
		}
	}
}

void AMainMenuPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(MainMenuUI))
	{
		MainMenuUI->RemoveFromParent();
	}
	MainMenuUI = nullptr;

	if (IsValid(ServerBrowserUI))
	{
		ServerBrowserUI->RemoveFromParent();
	}
	ServerBrowserUI = nullptr;

	if (IsValid(LoadingUI))
	{
		LoadingUI->RemoveFromParent();
	}
	LoadingUI = nullptr;

	Super::EndPlay(EndPlayReason);
}

bool AMainMenuPlayerController::IsAnyMenuVisible()
{
	return true;
}

void AMainMenuPlayerController::OnNetworkFailure(ENetworkFailure::Type FailureType, FString ErrorString)
{
	ShowServerBrowser();
	if (IsValid(ServerBrowserUI))
	{
		ServerBrowserUI->ShowErrorMessage(true, FText::FromString(ErrorString));
	}
}

void AMainMenuPlayerController::OnMenuButtonPressed()
{
	if (IsValid(SettingsUI) && SettingsUI->GetVisibility() == ESlateVisibility::Visible)
	{
		ShowSettingsUI(false);
		return;
	}

	if (IsValid(ServerBrowserUI) && ServerBrowserUI->GetVisibility() == ESlateVisibility::Visible)
	{
		ShowMainMenu();
		return;
	}
}

void AMainMenuPlayerController::ConnectToServer(FName ServerAddress)
{
	UGameplayStatics::OpenLevel(GetWorld(), ServerAddress);
}

void AMainMenuPlayerController::ShowMainMenu()
{
	if (IsValid(MainMenuUI))
	{
		MainMenuUI->SetVisibility(ESlateVisibility::Visible);
	}
	if (IsValid(ServerBrowserUI))
	{
		ServerBrowserUI->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (IsValid(LoadingUI))
	{
		LoadingUI->SetVisibility(ESlateVisibility::Collapsed);
	}
	UpdateMouseControl();
}

void AMainMenuPlayerController::ShowServerBrowser()
{
	if (IsValid(MainMenuUI))
	{
		MainMenuUI->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (IsValid(ServerBrowserUI))
	{
		ServerBrowserUI->SetVisibility(ESlateVisibility::Visible);
		ServerBrowserUI->RefreshList();
	}
	if (IsValid(LoadingUI))
	{
		LoadingUI->SetVisibility(ESlateVisibility::Collapsed);
	}
	UpdateMouseControl();
}

void AMainMenuPlayerController::ShowLoadingScreen()
{
	if (IsValid(MainMenuUI))
	{
		MainMenuUI->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (IsValid(ServerBrowserUI))
	{
		ServerBrowserUI->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (IsValid(LoadingUI))
	{
		LoadingUI->SetVisibility(ESlateVisibility::Visible);
	}
	ShowSettingsUI(false);
	UpdateMouseControl();
}