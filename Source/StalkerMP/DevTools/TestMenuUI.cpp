// Fill out your copyright notice in the Description page of Project Settings.


#include "TestMenuUI.h"

#include "DevToolsComponent.h"
#include "StalkerMP/Pawns/Spectator/Spectator.h"
#include "Camera/PlayerCameraManager.h"


void UTestMenuUI::RespawnAsPawn(TSubclassOf<APawn> PawnClass)
{
	APlayerController* PC = GetOwningPlayer();
	if (PC && PC->PlayerCameraManager && PawnClass)
	{
		Tools->Server_Respawn(PC->PlayerCameraManager->GetActorTransform(), PawnClass->IsChildOf(ASpectator::StaticClass()));
		CloseMenu();
	}
}

void UTestMenuUI::CloseMenu()
{
	Tools->HideMenu();
}

void UTestMenuUI::SetTimeOfDay(FTimecode FinalTime, int SecondsForChange)
{
	Tools->Server_ChangeTime(FinalTime, SecondsForChange, false);
}

void UTestMenuUI::AddTime(FTimecode Time, int SecondsForChange)
{
	Tools->Server_ChangeTime(Time, SecondsForChange, true);
}

void UTestMenuUI::SetAllowedWeathers(const TArray<FString> &AllowedWeathers)
{
	Tools->Server_SetAllowedWeathers(AllowedWeathers);
}

void UTestMenuUI::OverrideWeatherNormal(const FString &WeatherType, FTimecode StartTime, FTimecode StartTimeFull, FTimecode EndTimeFull, FTimecode EndTime)
{
	Tools->Server_OverrideWeather(WeatherType, StartTime, StartTimeFull, EndTimeFull, EndTime, false);
}

void UTestMenuUI::OverrideWeatherSpecial(const FString &WeatherType, FTimecode StartTime, FTimecode StartTimeFull, FTimecode EndTimeFull, FTimecode EndTime)
{
	Tools->Server_OverrideWeather(WeatherType, StartTime, StartTimeFull, EndTimeFull, EndTime, true);
}
