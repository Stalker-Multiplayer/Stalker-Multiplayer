// Fill out your copyright notice in the Description page of Project Settings.

#include "ServerBrowserUI.h"

#include "StalkerMP/DataClasses/ServerData.h"
#include "StalkerMP/GameModes/MainMenu/MainMenuPlayerController.h"
#include "StalkerMP/StalkerMPGameInstance.h"


void UServerBrowserUI::NativeConstruct()
{
	Super::NativeConstruct();

	UStalkerMPGameInstance* Instance = GetGameInstance<UStalkerMPGameInstance>();
	if (!Instance)
	{
		return;
	}

	UStalkerMPGameInstance::FOnSessionsFoundDelegate OnSessionsFoundDelegate = UStalkerMPGameInstance::FOnSessionsFoundDelegate::CreateUObject(this, &UServerBrowserUI::OnServersFound);
	OnSessionsFoundDelegateHandle = Instance->AddOnSessionsFoundDelegate_Handle(OnSessionsFoundDelegate);

	UStalkerMPGameInstance::FOnSessionFindCanceledDelegate OnSessionsFindCanceledDelegate = UStalkerMPGameInstance::FOnSessionFindCanceledDelegate::CreateUObject(this, &UServerBrowserUI::OnFindServersCanceled);
	OnSessionsFindCanceledDelegateHandle = Instance->AddOnSessionFindCanceledDelegate_Handle(OnSessionsFindCanceledDelegate);

	TWeakObjectPtr<UServerBrowserUI> WeakThis(this);
	UStalkerMPGameInstance::FOnSessionJoinCompleteDelegate OnSessionJoinCompleteDelegate = UStalkerMPGameInstance::FOnSessionJoinCompleteDelegate::CreateLambda([WeakThis](FString TravelURL, const EOnSessionJoinResult ResultType)
	{
		if (!WeakThis.IsValid())
		{
			return;
		}

		switch (ResultType)
		{
		case EOnSessionJoinResult::Success:
		case EOnSessionJoinResult::AlreadyInSession:
			if (AMainMenuPlayerController* Controller = WeakThis->GetOwningPlayer<AMainMenuPlayerController>())
			{
				Controller->ShowLoadingScreen();
				Controller->ClientTravel(TravelURL, ETravelType::TRAVEL_Absolute);
			}
			break;
		case EOnSessionJoinResult::SessionIsFull:
			WeakThis->ShowErrorMessage(true, FText::FromString("Session is full"));
			break;
		case EOnSessionJoinResult::SessionDoesNotExist:
			WeakThis->ShowErrorMessage(true, FText::FromString("Session does not exist"));
			break;
		case EOnSessionJoinResult::CouldNotRetrieveAddress:
			WeakThis->ShowErrorMessage(true, FText::FromString("Could not retrieve address"));
			break;
		case EOnSessionJoinResult::UnknownError:
			WeakThis->ShowErrorMessage(true, FText::FromString("Unknown error"));
			break;
		}
	});
	OnSessionJoinCompleteDelegateHandle = Instance->AddOnSessionJoinCompleteDelegate_Handle(OnSessionJoinCompleteDelegate);
}

void UServerBrowserUI::NativeDestruct()
{
	if (UStalkerMPGameInstance* Instance = GetGameInstance<UStalkerMPGameInstance>())
	{
		Instance->ClearOnSessionsFoundDelegate_Handle(OnSessionsFoundDelegateHandle);
		Instance->ClearOnSessionFindCanceledDelegate_Handle(OnSessionsFindCanceledDelegateHandle);
		Instance->ClearOnSessionJoinCompleteDelegate_Handle(OnSessionJoinCompleteDelegateHandle);
	}

	Super::NativeDestruct();
}

void UServerBrowserUI::RefreshList()
{
	if (UStalkerMPGameInstance* Instance = GetGameInstance<UStalkerMPGameInstance>())
	{
		ShowProgressMessage(true, FText::FromString("Searching..."));
		Instance->FindServers();
	}
}

void UServerBrowserUI::CancelCurrentProgress()
{
	if (UStalkerMPGameInstance* Instance = GetGameInstance<UStalkerMPGameInstance>())
	{
		Instance->CancelFindServers();
	}
}

void UServerBrowserUI::OnServersFound(TArray<UServerData*> Servers)
{
	ShowProgressMessage(false, FText::FromString(""));
	SetServersList(Servers);

	if (Servers.Num() <= 0)
	{
		ShowErrorMessage(true, FText::FromString("No servers found"));
	}
}

void UServerBrowserUI::OnFindServersCanceled(bool Successful)
{
	ShowProgressMessage(false, FText::FromString(""));
}

void UServerBrowserUI::CloseServerBrowser()
{
	if (AMainMenuPlayerController* Controller = GetOwningPlayer<AMainMenuPlayerController>())
	{
		Controller->ShowMainMenu();
	}
}

void UServerBrowserUI::CloseErrorMessage()
{
	ShowErrorMessage(false, FText::FromString(""));
}

void UServerBrowserUI::ConnectToServer(FName ServerAddress)
{
	if (AMainMenuPlayerController* Controller = GetOwningPlayer<AMainMenuPlayerController>())
	{
		Controller->ConnectToServer(ServerAddress);
	}
}
