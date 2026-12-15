#include "StalkerMP/Settings/VideoSettings.h"
#include "StalkerMP/Settings/PlayerSettings.h"

#if WITH_DEV_AUTOMATION_TESTS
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

	TSet<FString> Keys;
	for (const FVideoIntSetting& Setting : StalkerVideo::AdvancedSettings)
	{
		const FString Key(Setting.Key);
		TestFalse(Key + TEXT(" duplicate advanced setting"), Keys.Contains(Key));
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
#endif
