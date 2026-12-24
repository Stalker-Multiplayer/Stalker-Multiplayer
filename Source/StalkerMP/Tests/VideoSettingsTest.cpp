#include "StalkerMP/Settings/StalkerGameUserSettings.h"
#include "StalkerMP/Settings/VideoSettings.h"
#include "StalkerMP/Settings/PlayerSettings.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"
#include "StalkerMP/StalkerMPGameInstance.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlayerSettingsTest, "StalkerMP.Settings.Player",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlayerSettingsTest::RunTest(const FString& Parameters)
{
	// Legacy helper normalization checks (used during one-time legacy .cfg migration).
	UStalkerMPGameInstance* LegacySettings = NewObject<UStalkerMPGameInstance>();
	const FPlayerFloatSetting& Zoom = StalkerSettings::MinimapZoom;
	int32 LegacyChanges = 0;
	LegacySettings->OnFloatSettingValueUpdatedDelegate.AddLambda([&LegacyChanges](FString, float) { ++LegacyChanges; });
	LegacySettings->PutFloatSettingValue(Zoom.Group, Zoom.Key, -1.f);
	LegacySettings->PutFloatSettingValue(Zoom.Group, Zoom.Key, -1.f);
	TestEqual(TEXT("One notification per change"), LegacyChanges, 1);
	TestEqual(TEXT("HUD clamps an invalid zoom"), Zoom.Read(*LegacySettings), 0.f);
	TestEqual(TEXT("Reading leaves the profile unchanged"), LegacySettings->GetFloatSettingValue(Zoom.Group, Zoom.Key, 0.f), -1.f);
	TestEqual(TEXT("Negative sensitivity stays inverted"), StalkerSettings::VerticalSensitivity.Normalize(-2.f), -2.f);
	TestEqual(TEXT("Volumes cannot go below zero"), StalkerSettings::MusicVolume.Normalize(-2.f), 0.f);
	TestEqual(TEXT("Default minimap size"), StalkerSettings::ReadMinimapSize(*LegacySettings), 250);
	LegacySettings->OnFloatSettingValueUpdatedDelegate.Clear();

	// Consolidated UStalkerGameUserSettings player settings checks.
	UStalkerGameUserSettings* UserSettings = NewObject<UStalkerGameUserSettings>();
	UserSettings->SetToDefaults();

	int32 PlayerNotifications = 0;
	UserSettings->OnPlayerSettingsChanged.AddLambda([&PlayerNotifications](const UStalkerGameUserSettings&)
	{
		++PlayerNotifications;
	});

	// Reading defaults must never mutate or broadcast.
	TestEqual(TEXT("Default CrosshairLinesGap"), UserSettings->GetCrosshairLinesGap(), 0.0f);
	TestEqual(TEXT("Default CrosshairLinesLength"), UserSettings->GetCrosshairLinesLength(), 10.0f);
	TestEqual(TEXT("Default CrosshairLinesThickness"), UserSettings->GetCrosshairLinesThickness(), 2.0f);
	TestEqual(TEXT("Default CrosshairInaccuracyScale"), UserSettings->GetCrosshairInaccuracyScale(), 1.0f);
	TestEqual(TEXT("Default MinimapSize"), UserSettings->GetMinimapSize(), 250);
	TestEqual(TEXT("Default MinimapZoom"), UserSettings->GetMinimapZoom(), 8.0f);
	TestEqual(TEXT("Default MinimapIconsScale"), UserSettings->GetMinimapIconsScale(), 1.0f);
	TestEqual(TEXT("Default MapIconsScale"), UserSettings->GetMapIconsScale(), 1.0f);
	TestFalse(TEXT("Default HideUI is false"), UserSettings->GetHideUI());
	TestEqual(TEXT("Default MasterVolume"), UserSettings->GetMasterVolume(), 1.0f);
	TestEqual(TEXT("Default GameVolume"), UserSettings->GetGameVolume(), 1.0f);
	TestEqual(TEXT("Default MusicVolume"), UserSettings->GetMusicVolume(), 1.0f);
	TestEqual(TEXT("Default HorizontalSensitivity"), UserSettings->GetHorizontalSensitivity(), 1.0f);
	TestEqual(TEXT("Default VerticalSensitivity"), UserSettings->GetVerticalSensitivity(), 1.0f);
	TestEqual(TEXT("Reading getters never broadcasts"), PlayerNotifications, 0);

	// Clamping & normalization
	UserSettings->SetCrosshairLinesGap(-5.0f);
	TestEqual(TEXT("CrosshairLinesGap clamps below 0"), UserSettings->GetCrosshairLinesGap(), 0.0f);
	UserSettings->SetCrosshairLinesLength(std::numeric_limits<float>::quiet_NaN());
	TestEqual(TEXT("CrosshairLinesLength NaN falls back to default"), UserSettings->GetCrosshairLinesLength(), 10.0f);
	UserSettings->SetMinimapSize(-100);
	TestEqual(TEXT("MinimapSize clamps below 0"), UserSettings->GetMinimapSize(), 0);
	UserSettings->SetMasterVolume(-0.5f);
	TestEqual(TEXT("MasterVolume clamps below 0"), UserSettings->GetMasterVolume(), 0.0f);
	UserSettings->SetGameVolume(2.5f);
	TestEqual(TEXT("GameVolume clamps above 1"), UserSettings->GetGameVolume(), 1.0f);
	UserSettings->SetMusicVolume(0.4f);
	TestEqual(TEXT("MusicVolume stores valid value"), UserSettings->GetMusicVolume(), 0.4f);
	UserSettings->SetHorizontalSensitivity(-1.75f);
	TestEqual(TEXT("Negative horizontal sensitivity stays inverted"), UserSettings->GetHorizontalSensitivity(), -1.75f);
	UserSettings->SetVerticalSensitivity(std::numeric_limits<float>::quiet_NaN());
	TestEqual(TEXT("Vertical sensitivity NaN falls back to default"), UserSettings->GetVerticalSensitivity(), 1.0f);
	UserSettings->SetHideUI(true);
	TestTrue(TEXT("HideUI updates"), UserSettings->GetHideUI());

	// Delegate broadcast (without saving to disk)
	UserSettings->ApplyPlayerSettings(false);
	TestEqual(TEXT("ApplyPlayerSettings broadcasts once"), PlayerNotifications, 1);

	// ResetVideoSettingsToDefaults must preserve General, Sound, and sensitivity settings
	UserSettings->ResetVideoSettingsToDefaults();
	TestEqual(TEXT("ResetVideoSettings preserves MusicVolume"), UserSettings->GetMusicVolume(), 0.4f);
	TestEqual(TEXT("ResetVideoSettings preserves HorizontalSensitivity"), UserSettings->GetHorizontalSensitivity(), -1.75f);
	TestTrue(TEXT("ResetVideoSettings preserves HideUI"), UserSettings->GetHideUI());

	// Keybind-only Controls.cfg should not trigger legacy player settings import
	UStalkerMPGameInstance* KeybindsOnly = NewObject<UStalkerMPGameInstance>();
	KeybindsOnly->PutStringSettingValue(ESettingsType::Controls, TEXT("Jump"), TEXT("SpaceBar,False,False,False,False"));
	TestFalse(TEXT("Keybind-only Controls.cfg does not import player settings"),
		UserSettings->ImportLegacyPlayerSettings(*KeybindsOnly, true));

	// Legacy General.cfg, Sound.cfg, and Controls.cfg sensitivity import (overlay mode)
	UStalkerMPGameInstance* LegacyPlayer = NewObject<UStalkerMPGameInstance>();
	LegacyPlayer->PutFloatSettingValue(ESettingsType::General, StalkerSettings::CrosshairLinesGap.Key, 4.5f);
	LegacyPlayer->PutFloatSettingValue(ESettingsType::General, StalkerSettings::CrosshairLinesLength.Key, 14.0f);
	LegacyPlayer->PutFloatSettingValue(ESettingsType::General, StalkerSettings::CrosshairLinesThickness.Key, 3.0f);
	LegacyPlayer->PutFloatSettingValue(ESettingsType::General, StalkerSettings::CrosshairInaccuracyScale.Key, 1.5f);
	LegacyPlayer->PutIntSettingValue(ESettingsType::General, StalkerSettings::MinimapSizeKey, 320);
	LegacyPlayer->PutFloatSettingValue(ESettingsType::General, StalkerSettings::MinimapZoom.Key, 12.0f);
	LegacyPlayer->PutFloatSettingValue(ESettingsType::General, StalkerSettings::MinimapIconsScale.Key, 1.25f);
	LegacyPlayer->PutFloatSettingValue(ESettingsType::General, StalkerSettings::MapIconsScale.Key, 1.5f);
	LegacyPlayer->PutIntSettingValue(ESettingsType::General, StalkerSettings::HideUIKey, 1);
	LegacyPlayer->PutFloatSettingValue(ESettingsType::Sound, StalkerSettings::MasterVolume.Key, 0.8f);
	LegacyPlayer->PutFloatSettingValue(ESettingsType::Sound, StalkerSettings::GameVolume.Key, 0.6f);
	LegacyPlayer->PutFloatSettingValue(ESettingsType::Sound, StalkerSettings::MusicVolume.Key, 0.25f);
	LegacyPlayer->PutFloatSettingValue(ESettingsType::Controls, StalkerSettings::HorizontalSensitivity.Key, 1.8f);
	LegacyPlayer->PutFloatSettingValue(ESettingsType::Controls, StalkerSettings::VerticalSensitivity.Key, -0.9f);

	UserSettings->SetFieldOfView(105);
	TestTrue(TEXT("Legacy player settings overlay import succeeds"), UserSettings->ImportLegacyPlayerSettings(*LegacyPlayer, true));
	TestEqual(TEXT("Player overlay import preserves video FOV"), UserSettings->GetFieldOfView(), 105);
	TestEqual(TEXT("Imported CrosshairLinesGap"), UserSettings->GetCrosshairLinesGap(), 4.5f);
	TestEqual(TEXT("Imported CrosshairLinesLength"), UserSettings->GetCrosshairLinesLength(), 14.0f);
	TestEqual(TEXT("Imported CrosshairLinesThickness"), UserSettings->GetCrosshairLinesThickness(), 3.0f);
	TestEqual(TEXT("Imported CrosshairInaccuracyScale"), UserSettings->GetCrosshairInaccuracyScale(), 1.5f);
	TestEqual(TEXT("Imported MinimapSize"), UserSettings->GetMinimapSize(), 320);
	TestEqual(TEXT("Imported MinimapZoom"), UserSettings->GetMinimapZoom(), 12.0f);
	TestEqual(TEXT("Imported MinimapIconsScale"), UserSettings->GetMinimapIconsScale(), 1.25f);
	TestEqual(TEXT("Imported MapIconsScale"), UserSettings->GetMapIconsScale(), 1.5f);
	TestTrue(TEXT("Imported HideUI"), UserSettings->GetHideUI());
	TestEqual(TEXT("Imported MasterVolume"), UserSettings->GetMasterVolume(), 0.8f);
	TestEqual(TEXT("Imported GameVolume"), UserSettings->GetGameVolume(), 0.6f);
	TestEqual(TEXT("Imported MusicVolume"), UserSettings->GetMusicVolume(), 0.25f);
	TestEqual(TEXT("Imported HorizontalSensitivity"), UserSettings->GetHorizontalSensitivity(), 1.8f);
	TestEqual(TEXT("Imported VerticalSensitivity"), UserSettings->GetVerticalSensitivity(), -0.9f);

	UserSettings->OnPlayerSettingsChanged.Clear();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStalkerVideoSettingsTest, "StalkerMP.Settings.Video",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FStalkerVideoSettingsTest::RunTest(const FString& Parameters)
{
	UStalkerMPGameInstance* Settings = NewObject<UStalkerMPGameInstance>();
	TestTrue(TEXT("Default resolution"), StalkerVideo::ReadResolution(*Settings) == FIntPoint(1024, 768));
	Settings->PutStringSettingValue(ESettingsType::Video, TEXT("ScreenResolution"), TEXT("1920.0x1080.0"));
	TestTrue(TEXT("Legacy resolution"), StalkerVideo::ReadResolution(*Settings) == FIntPoint(1920, 1080));
	Settings->PutStringSettingValue(ESettingsType::Video, TEXT("ScreenResolution"), TEXT("1600x900"));
	TestTrue(TEXT("Integer resolution"), StalkerVideo::ReadResolution(*Settings) == FIntPoint(1600, 900));

	Settings->PutStringSettingValue(ESettingsType::Video, TEXT("ScreenResolution"), TEXT("invalid"));
	TestTrue(TEXT("Invalid resolution uses a usable fallback"), StalkerVideo::ReadResolution(*Settings) == FIntPoint(1024, 768));
	Settings->PutIntSettingValue(ESettingsType::Video, StalkerVideo::FieldOfView.Key, 190);
	TestEqual(TEXT("Runtime and UI use the same FOV range"), StalkerVideo::FieldOfView.Read(*Settings), 120);
	TestEqual(TEXT("Reading a value never rewrites it"), Settings->GetIntSettingValue(
		ESettingsType::Video, StalkerVideo::FieldOfView.Key, 0), 190);

	const FVideoIntSetting LegacyIntSettings[] = {
		StalkerVideo::AntialiasingMethod, StalkerVideo::AntialiasingQuality, StalkerVideo::EffectsQuality,
		StalkerVideo::PostProcessQuality, StalkerVideo::ShadowQuality, StalkerVideo::TextureQuality,
		StalkerVideo::AmbientOcclusion, StalkerVideo::Bloom, StalkerVideo::Parallax,
		StalkerVideo::FoliageDensity, StalkerVideo::FoliageDistance, StalkerVideo::ShowFPS,
		StalkerVideo::FPSLimit, StalkerVideo::VSync
	};
	TSet<FString> Keys;
	for (const FVideoIntSetting& Setting : LegacyIntSettings)
	{
		const FString Key(Setting.Key);
		TestFalse(Key + TEXT(" duplicate legacy video setting"), Keys.Contains(Key));
		Keys.Add(Key);
		TestEqual(Key + TEXT(" fallback"), Setting.Read(*Settings), Setting.DefaultValue);
	}

	TestEqual(TEXT("Unlimited in game"), StalkerVideo::EffectiveFPSLimit(0, false), 0);
	TestEqual(TEXT("Unlimited in menu"), StalkerVideo::EffectiveFPSLimit(0, true), 60);
	TestEqual(TEXT("Low limit in lobby"), StalkerVideo::EffectiveFPSLimit(30, true), 30);
	TestEqual(TEXT("Unknown limit falls back to unlimited"), StalkerVideo::EffectiveFPSLimit(-1, false), 0);
	Settings->PutIntSettingValue(ESettingsType::Video, TEXT("FPSLimit"), 144);
	TestEqual(TEXT("Menu limit"), StalkerVideo::EffectiveFPSLimit(StalkerVideo::FPSLimit.Read(*Settings), true), 60);
	TestEqual(TEXT("Restore limit in game"), StalkerVideo::EffectiveFPSLimit(StalkerVideo::FPSLimit.Read(*Settings), false), 144);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStalkerGameUserSettingsTest, "StalkerMP.Settings.GameUserSettings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FStalkerGameUserSettingsTest::RunTest(const FString& Parameters)
{
	UStalkerGameUserSettings* UserSettings = NewObject<UStalkerGameUserSettings>();
	UserSettings->SetToDefaults();
	TestEqual(TEXT("Default overall preset is High"), UserSettings->GetOverallScalabilityLevel(), 2);
	TestEqual(TEXT("Default AA method is TSR"), UserSettings->GetAntiAliasingMethod(), 4);
	TestEqual(TEXT("Default Volumetric Clouds is Medium"), UserSettings->GetVolumetricCloudsQuality(), 1);
	TestEqual(TEXT("Default ScreenPercentage is 100"), UserSettings->GetScreenPercentageInt(), 100);
	TestEqual(TEXT("Default FOV is 90"), UserSettings->GetFieldOfView(), 90);

	UserSettings->SetOverallScalabilityLevel(1);
	TestEqual(TEXT("Medium preset disables Volumetric Clouds"), UserSettings->GetVolumetricCloudsQuality(), 0);
	UserSettings->SetOverallScalabilityLevel(3);
	TestEqual(TEXT("Epic preset enables Volumetric Cloud Shadows"), UserSettings->GetVolumetricCloudsQuality(), 2);
	UserSettings->SetGlobalIlluminationQuality(1);
	TestEqual(TEXT("Divergent GI switches overall preset to Custom (-1)"), UserSettings->GetOverallScalabilityLevel(), -1);

	// Legacy Video.cfg overlay import (as used by ZatonBenchmark & Gauntlet)
	UStalkerMPGameInstance* LegacySettings = NewObject<UStalkerMPGameInstance>();
	LegacySettings->PutStringSettingValue(ESettingsType::Video, TEXT("ScreenResolution"), TEXT("1920.0x1080.0"));
	LegacySettings->PutIntSettingValue(ESettingsType::Video, TEXT("AntialiasingMethod"), 2);
	LegacySettings->PutIntSettingValue(ESettingsType::Video, TEXT("EffectsQuality"), 1);
	LegacySettings->PutIntSettingValue(ESettingsType::Video, TEXT("FoliageDensity"), 3);
	LegacySettings->PutIntSettingValue(ESettingsType::Video, TEXT("FoliageDistance"), 1);
	LegacySettings->PutIntSettingValue(ESettingsType::Video, TEXT("FPSLimit"), 60);
	LegacySettings->PutIntSettingValue(ESettingsType::Video, TEXT("VSync"), 1);

	TestTrue(TEXT("Overlay import succeeds"), UserSettings->ImportLegacyVideoSettings(*LegacySettings, true));
	TestTrue(TEXT("Overlay flag is set"), UserSettings->IsUsingSettingsOverlay());
	TestTrue(TEXT("Legacy resolution parsed"), UserSettings->GetScreenResolution() == FIntPoint(1920, 1080));
	TestEqual(TEXT("Legacy AA 2 maps to TSR (4)"), UserSettings->GetAntiAliasingMethod(), 4);
	TestEqual(TEXT("Missing GI inherits EffectsQuality"), UserSettings->GetGlobalIlluminationQuality(), 1);
	TestEqual(TEXT("Missing Reflections inherits EffectsQuality"), UserSettings->GetReflectionQuality(), 1);
	TestEqual(TEXT("Missing Clouds inherits EffectsQuality tier"), UserSettings->GetVolumetricCloudsQuality(), 0);
	TestEqual(TEXT("Legacy FoliageDensity maps to FoliageQuality"), UserSettings->GetFoliageQuality(), 3);
	TestEqual(TEXT("Legacy FoliageDistance maps to ViewDistanceQuality"), UserSettings->GetViewDistanceQuality(), 1);
	TestEqual(TEXT("FPSLimit imported"), UserSettings->GetFPSLimitInt(), 60);
	TestTrue(TEXT("VSync imported"), UserSettings->IsVSyncEnabled());

	// Verify runtime AA CVar updates are not blocked by ECVF_SetByProjectSetting.
	if (IConsoleVariable* AACVar = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod")))
	{
		const int32 OriginalAA = AACVar->GetInt();

		UserSettings->SetAntiAliasingMethod(1);
		UserSettings->ApplyNonResolutionSettings();
		TestEqual(TEXT("GameUserSettings can switch r.AntiAliasingMethod to FXAA"), AACVar->GetInt(), 1);

		UserSettings->SetAntiAliasingMethod(4);
		UserSettings->ApplyNonResolutionSettings();
		TestEqual(TEXT("GameUserSettings can switch r.AntiAliasingMethod back to TSR"), AACVar->GetInt(), 4);

		AACVar->SetWithCurrentPriority(OriginalAA);
	}
	return true;
}
#endif
