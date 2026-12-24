#include "StalkerMP/Settings/StalkerGameUserSettings.h"
#include "StalkerMP/Settings/VideoSettings.h"
#include "StalkerMP/Settings/PlayerSettings.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"
#include "StalkerMP/StalkerMPGameInstance.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlayerSettingsTest, "StalkerMP.Settings.Player",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlayerSettingsTest::RunTest(const FString& Parameters)
{
	UStalkerMPGameInstance* Settings = NewObject<UStalkerMPGameInstance>();
	const FPlayerFloatSetting& Zoom = StalkerSettings::MinimapZoom;
	int32 Changes = 0;
	Settings->OnFloatSettingValueUpdatedDelegate.AddLambda([&Changes](FString, float) { ++Changes; });
	Settings->PutFloatSettingValue(Zoom.Group, Zoom.Key, -1.f);
	Settings->PutFloatSettingValue(Zoom.Group, Zoom.Key, -1.f);
	TestEqual(TEXT("One notification per change"), Changes, 1);
	TestEqual(TEXT("HUD clamps an invalid zoom"), Zoom.Read(*Settings), 0.f);
	TestEqual(TEXT("Reading leaves the profile unchanged"), Settings->GetFloatSettingValue(Zoom.Group, Zoom.Key, 0.f), -1.f);
	TestEqual(TEXT("Negative sensitivity stays inverted"), StalkerSettings::VerticalSensitivity.Normalize(-2.f), -2.f);
	TestEqual(TEXT("Volumes cannot go below zero"), StalkerSettings::MusicVolume.Normalize(-2.f), 0.f);
	TestEqual(TEXT("Default minimap size"), StalkerSettings::ReadMinimapSize(*Settings), 250);
	Settings->OnFloatSettingValueUpdatedDelegate.Clear();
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
