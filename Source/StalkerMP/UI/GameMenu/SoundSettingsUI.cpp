// Fill out your copyright notice in the Description page of Project Settings.

#include "SoundSettingsUI.h"
#include "StalkerMP/Settings/PlayerSettings.h"

#include "StalkerMP/StalkerMPGameInstance.h"

#include "Templates/UnrealTemplate.h"

void USoundSettingsUI::NativeConstruct()
{
	TGuardValue<bool> Initializing(bIsInitializing, true);
	Super::NativeConstruct();

	UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
	if (!Settings)
	{
		return;
	}

	SetMasterVolume(StalkerSettings::MasterVolume.Read(*Settings));
	SetGameVolume(StalkerSettings::GameVolume.Read(*Settings));
	SetMusicVolume(StalkerSettings::MusicVolume.Read(*Settings));
}

void USoundSettingsUI::SetMasterVolume(float Volume)
{
	Volume = StalkerSettings::MasterVolume.Normalize(Volume);
	OnMasterVolumeUpdated(Volume);

	ApplyFloatSetting(StalkerSettings::MasterVolume.Group, StalkerSettings::MasterVolume.Key, Volume);
}

void USoundSettingsUI::SetGameVolume(float Volume)
{
	Volume = StalkerSettings::GameVolume.Normalize(Volume);
	OnGameVolumeUpdated(Volume);

	ApplyFloatSetting(StalkerSettings::GameVolume.Group, StalkerSettings::GameVolume.Key, Volume);
}

void USoundSettingsUI::SetMusicVolume(float Volume)
{
	Volume = StalkerSettings::MusicVolume.Normalize(Volume);
	OnMusicVolumeUpdated(Volume);

	ApplyFloatSetting(StalkerSettings::MusicVolume.Group, StalkerSettings::MusicVolume.Key, Volume);
}
