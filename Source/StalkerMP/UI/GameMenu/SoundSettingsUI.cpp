#include "SoundSettingsUI.h"

#include "StalkerMP/Settings/StalkerGameUserSettings.h"

#define LOCTEXT_NAMESPACE "SoundSettings"

void USoundSettingsUI::BuildSettingItems()
{
	AddHeader(LOCTEXT("HeaderVolume", "Audio Volume"));

	AddScalar(
		LOCTEXT("MasterVolume", "Master Volume"),
		LOCTEXT("MasterVolumeDesc", "Overall volume for all game audio."),
		0.0f, 100.0f, 1.0f, true, LOCTEXT("UnitPercent", "%"),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			const float Normalized = Settings ? Settings->GetMasterVolume() : 1.0f;
			return FMath::Clamp(Normalized * 100.0f, 0.0f, 100.0f);
		},
		[](float Percent)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetMasterVolume(Percent / 100.0f);
				Settings->ApplyPlayerSettings(true);
			}
		});

	AddScalar(
		LOCTEXT("GameVolume", "Effects & Environment Volume"),
		LOCTEXT("GameVolumeDesc", "Volume of weapons, footsteps, ambient sounds, and anomalies."),
		0.0f, 100.0f, 1.0f, true, LOCTEXT("UnitPercent", "%"),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			const float Normalized = Settings ? Settings->GetGameVolume() : 1.0f;
			return FMath::Clamp(Normalized * 100.0f, 0.0f, 100.0f);
		},
		[](float Percent)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetGameVolume(Percent / 100.0f);
				Settings->ApplyPlayerSettings(true);
			}
		});

	AddScalar(
		LOCTEXT("MusicVolume", "Music Volume"),
		LOCTEXT("MusicVolumeDesc", "Volume of main menu and ambient music."),
		0.0f, 100.0f, 1.0f, true, LOCTEXT("UnitPercent", "%"),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			const float Normalized = Settings ? Settings->GetMusicVolume() : 1.0f;
			return FMath::Clamp(Normalized * 100.0f, 0.0f, 100.0f);
		},
		[](float Percent)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetMusicVolume(Percent / 100.0f);
				Settings->ApplyPlayerSettings(true);
			}
		});
}

#undef LOCTEXT_NAMESPACE
