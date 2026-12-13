// Fill out your copyright notice in the Description page of Project Settings.

#include "BaseMenuUI.h"

#include "StalkerMP/StalkerMPGameInstance.h"

// Put broadcasts changes to the game even during initialization. Only user edits go to disk.
void UBaseMenuUI::ApplyIntSetting(ESettingsType Type, const FString& Key, int Value)
{
	if (UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>())
	{
		Settings->PutIntSettingValue(Type, Key, Value);
		if (!bIsInitializing)
		{
			Settings->SaveSettings(Type);
		}
	}
}

void UBaseMenuUI::ApplyFloatSetting(ESettingsType Type, const FString& Key, float Value)
{
	if (UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>())
	{
		Settings->PutFloatSettingValue(Type, Key, Value);
		if (!bIsInitializing)
		{
			Settings->SaveSettings(Type);
		}
	}
}
