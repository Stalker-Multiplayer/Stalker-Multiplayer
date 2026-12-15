// Fill out your copyright notice in the Description page of Project Settings.

#include "ServerListEntryWidget.h"

#include "StalkerMP/DataClasses/ServerData.h"
#include "StalkerMP/GameModes/MainMenu/ServerBrowserUI.h"
#include "StalkerMP/Online/StalkerSessionSubsystem.h"
#include "Engine/GameInstance.h"

#include "OnlineSessionSettings.h"



void UServerListEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	ServerData = Cast<UServerData>(ListItemObject);
}

void UServerListEntryWidget::Connect()
{
	UStalkerSessionSubsystem* Sessions = UGameInstance::GetSubsystem<UStalkerSessionSubsystem>(GetGameInstance());
	if (Sessions && IsValid(ServerData))
	{
		Sessions->JoinServer(ServerData->GetSessionId());
	}
}

FString UServerListEntryWidget::GetServerName()
{
	return IsValid(ServerData) ? ServerData->GetServerName() : FString();
}

FString UServerListEntryWidget::GetGameMode()
{
	return IsValid(ServerData) ? ServerData->GetGameMode() : FString();
}

FString UServerListEntryWidget::GetMapName()
{
	return IsValid(ServerData) ? ServerData->GetMapName() : FString();
}

FString UServerListEntryWidget::GetGameVersion()
{
	return IsValid(ServerData) ? ServerData->GetGameVersion() : FString();
}

int UServerListEntryWidget::GetPlayersCount()
{
	return IsValid(ServerData) ? ServerData->GetPlayersCount() : 0;
}

int UServerListEntryWidget::GetMaxPlayersCount()
{
	return IsValid(ServerData) ? ServerData->GetMaxPlayersCount() : 0;
}

int UServerListEntryWidget::GetPing()
{
	return IsValid(ServerData) ? ServerData->GetPing() : 0;
}
