#include "ServerBrowserUI.h"

#include "StalkerMP/DataClasses/ServerData.h"
#include "StalkerMP/GameModes/MainMenu/MainMenuPlayerController.h"
#include "StalkerMP/Online/StalkerSessionSubsystem.h"
#include "Engine/GameInstance.h"

void UServerBrowserUI::NativeConstruct()
{
	Super::NativeConstruct();
	if (UStalkerSessionSubsystem* Sessions = UGameInstance::GetSubsystem<UStalkerSessionSubsystem>(GetGameInstance()))
	{
		Sessions->OnSessionsFound.AddUObject(this, &UServerBrowserUI::OnServersFound);
		Sessions->OnSessionFindCanceled.AddUObject(this, &UServerBrowserUI::OnFindServersCanceled);
		Sessions->OnSessionJoinComplete.AddUObject(this, &UServerBrowserUI::OnJoinSessionComplete);
	}
}

void UServerBrowserUI::NativeDestruct()
{
	if (UStalkerSessionSubsystem* Sessions = UGameInstance::GetSubsystem<UStalkerSessionSubsystem>(GetGameInstance()))
	{
		Sessions->OnSessionsFound.RemoveAll(this);
		Sessions->OnSessionFindCanceled.RemoveAll(this);
		Sessions->OnSessionJoinComplete.RemoveAll(this);
	}
	Super::NativeDestruct();
}

void UServerBrowserUI::OnJoinSessionComplete(const FString& TravelURL, EOnJoinSessionCompleteResult::Type ResultType)
{
	switch (ResultType)
	{
	case EOnJoinSessionCompleteResult::Success:
	case EOnJoinSessionCompleteResult::AlreadyInSession:
		if (AMainMenuPlayerController* Controller = GetOwningPlayer<AMainMenuPlayerController>())
		{
			Controller->ShowLoadingScreen();
			Controller->ClientTravel(TravelURL, ETravelType::TRAVEL_Absolute);
		}
		break;
	case EOnJoinSessionCompleteResult::SessionIsFull:
		ShowErrorMessage(true, FText::FromString("Session is full"));
		break;
	case EOnJoinSessionCompleteResult::SessionDoesNotExist:
		ShowErrorMessage(true, FText::FromString("Session does not exist"));
		break;
	case EOnJoinSessionCompleteResult::CouldNotRetrieveAddress:
		ShowErrorMessage(true, FText::FromString("Could not retrieve address"));
		break;
	case EOnJoinSessionCompleteResult::UnknownError:
		ShowErrorMessage(true, FText::FromString("Unknown error"));
		break;
	}
}

void UServerBrowserUI::RefreshList()
{
	if (UStalkerSessionSubsystem* Sessions = UGameInstance::GetSubsystem<UStalkerSessionSubsystem>(GetGameInstance()))
	{
		ShowProgressMessage(true, FText::FromString("Searching..."));
		Sessions->FindServers();
	}
}

void UServerBrowserUI::CancelCurrentProgress()
{
	if (UStalkerSessionSubsystem* Sessions = UGameInstance::GetSubsystem<UStalkerSessionSubsystem>(GetGameInstance()))
	{
		Sessions->CancelFindServers();
	}
}

void UServerBrowserUI::OnServersFound(const TArray<UServerData*>& Servers)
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
