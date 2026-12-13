#include "StalkerMP/Settings/VideoSettings.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "StalkerMP/StalkerMPGameInstance.h"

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
