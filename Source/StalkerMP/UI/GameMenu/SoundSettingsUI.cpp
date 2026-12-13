// Fill out your copyright notice in the Description page of Project Settings.

#include "SoundSettingsUI.h"

#include "StalkerMP/GameModes/BasePlayerController.h"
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

	SetMasterVolume(Settings->GetFloatSettingValue(
		ESettingsType::Sound,
		ABasePlayerController::MASTER_VOLUME_SETTING_KEY,
		ABasePlayerController::DEFAULT_MASTER_VOLUME));
	SetGameVolume(Settings->GetFloatSettingValue(
		ESettingsType::Sound,
		ABasePlayerController::GAME_VOLUME_SETTING_KEY,
		ABasePlayerController::DEFAULT_GAME_VOLUME));
	SetMusicVolume(Settings->GetFloatSettingValue(
		ESettingsType::Sound,
		ABasePlayerController::MUSIC_VOLUME_SETTING_KEY,
		ABasePlayerController::DEFAULT_MUSIC_VOLUME));
}

void USoundSettingsUI::SetMasterVolume(float Volume)
{
	Volume = NormalizeVolume(Volume);
	OnMasterVolumeUpdated(Volume);

	ApplyFloatSetting(ESettingsType::Sound, ABasePlayerController::MASTER_VOLUME_SETTING_KEY, Volume);
}

void USoundSettingsUI::SetGameVolume(float Volume)
{
	Volume = NormalizeVolume(Volume);
	OnGameVolumeUpdated(Volume);

	ApplyFloatSetting(ESettingsType::Sound, ABasePlayerController::GAME_VOLUME_SETTING_KEY, Volume);
}

void USoundSettingsUI::SetMusicVolume(float Volume)
{
	Volume = NormalizeVolume(Volume);
	OnMusicVolumeUpdated(Volume);

	ApplyFloatSetting(ESettingsType::Sound, ABasePlayerController::MUSIC_VOLUME_SETTING_KEY, Volume);
}

float USoundSettingsUI::NormalizeVolume(float Volume)
{
	if (Volume < 0)
	{
		Volume = 0;
	}

	return Volume;
}
