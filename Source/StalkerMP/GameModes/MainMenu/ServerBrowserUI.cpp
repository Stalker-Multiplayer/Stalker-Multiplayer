#include "ServerBrowserUI.h"

#include "StalkerMP/DataClasses/ServerData.h"
#include "StalkerMP/GameModes/MainMenu/MainMenuPlayerController.h"
#include "StalkerMP/Online/StalkerSessionSubsystem.h"
#include "Engine/GameInstance.h"

#define LOCTEXT_NAMESPACE "StalkerServerBrowser"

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
		ShowErrorMessage(true, LOCTEXT("SessionIsFull", "Session is full"));
		break;
	case EOnJoinSessionCompleteResult::SessionDoesNotExist:
		ShowErrorMessage(true, LOCTEXT("SessionDoesNotExist", "Session does not exist"));
		break;
	case EOnJoinSessionCompleteResult::CouldNotRetrieveAddress:
		ShowErrorMessage(true, LOCTEXT("CouldNotRetrieveAddress", "Could not retrieve address"));
		break;
	case EOnJoinSessionCompleteResult::UnknownError:
		ShowErrorMessage(true, LOCTEXT("UnknownError", "Unknown error"));
		break;
	}
}

void UServerBrowserUI::RefreshList()
{
	if (UStalkerSessionSubsystem* Sessions = UGameInstance::GetSubsystem<UStalkerSessionSubsystem>(GetGameInstance()))
	{
		ShowProgressMessage(true, LOCTEXT("Searching", "Searching..."));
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
	ShowProgressMessage(false, FText::GetEmpty());
	SetServersList(Servers);

	if (Servers.Num() <= 0)
	{
		ShowErrorMessage(true, LOCTEXT("NoServersFound", "No servers found"));
	}
}

void UServerBrowserUI::OnFindServersCanceled(bool Successful)
{
	ShowProgressMessage(false, FText::GetEmpty());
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
	ShowErrorMessage(false, FText::GetEmpty());
}

void UServerBrowserUI::ConnectToServer(FName ServerAddress)
{
	if (AMainMenuPlayerController* Controller = GetOwningPlayer<AMainMenuPlayerController>())
	{
		Controller->ConnectToServer(ServerAddress);
	}
}

#undef LOCTEXT_NAMESPACE
