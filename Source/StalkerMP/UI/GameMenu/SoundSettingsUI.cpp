#include "SoundSettingsUI.h"

#include "StalkerMP/Settings/PlayerSettings.h"
#include "StalkerMP/StalkerMPGameInstance.h"

#define LOCTEXT_NAMESPACE "SoundSettings"

void USoundSettingsUI::BuildSettingItems()
{
	AddHeader(LOCTEXT("HeaderVolume", "Audio Volume"));

	AddScalar(
		LOCTEXT("MasterVolume", "Master Volume"),
		LOCTEXT("MasterVolumeDesc", "Overall volume for all game audio."),
		0.0f, 100.0f, 1.0f, true, LOCTEXT("UnitPercent", "%"),
		[this]()
		{
			UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
			const float Normalized = Settings ? StalkerSettings::MasterVolume.Read(*Settings) : StalkerSettings::MasterVolume.DefaultValue;
			return FMath::Clamp(Normalized * 100.0f, 0.0f, 100.0f);
		},
		[this](float Percent)
		{
			ApplyFloatSetting(StalkerSettings::MasterVolume.Group, StalkerSettings::MasterVolume.Key,
				StalkerSettings::MasterVolume.Normalize(Percent / 100.0f));
		});

	AddScalar(
		LOCTEXT("GameVolume", "Effects & Environment Volume"),
		LOCTEXT("GameVolumeDesc", "Volume of weapons, footsteps, ambient sounds, and anomalies."),
		0.0f, 100.0f, 1.0f, true, LOCTEXT("UnitPercent", "%"),
		[this]()
		{
			UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
			const float Normalized = Settings ? StalkerSettings::GameVolume.Read(*Settings) : StalkerSettings::GameVolume.DefaultValue;
			return FMath::Clamp(Normalized * 100.0f, 0.0f, 100.0f);
		},
		[this](float Percent)
		{
			ApplyFloatSetting(StalkerSettings::GameVolume.Group, StalkerSettings::GameVolume.Key,
				StalkerSettings::GameVolume.Normalize(Percent / 100.0f));
		});

	AddScalar(
		LOCTEXT("MusicVolume", "Music Volume"),
		LOCTEXT("MusicVolumeDesc", "Volume of main menu and ambient music."),
		0.0f, 100.0f, 1.0f, true, LOCTEXT("UnitPercent", "%"),
		[this]()
		{
			UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
			const float Normalized = Settings ? StalkerSettings::MusicVolume.Read(*Settings) : StalkerSettings::MusicVolume.DefaultValue;
			return FMath::Clamp(Normalized * 100.0f, 0.0f, 100.0f);
		},
		[this](float Percent)
		{
			ApplyFloatSetting(StalkerSettings::MusicVolume.Group, StalkerSettings::MusicVolume.Key,
				StalkerSettings::MusicVolume.Normalize(Percent / 100.0f));
		});
}

#undef LOCTEXT_NAMESPACE
