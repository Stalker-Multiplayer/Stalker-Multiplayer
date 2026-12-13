#include "VideoSettings.h"

#include "StalkerMP/StalkerMPGameInstance.h"

int FVideoIntSetting::Read(UStalkerMPGameInstance& Settings) const
{
	return Settings.GetIntSettingValue(ESettingsType::Video, Key, DefaultValue);
}

namespace StalkerVideo
{
	const TArray<int> FPSLimitOptions = { 30, 60, 90, 120, 144, 165, 240, 0 };

	float ReadBrightness(UStalkerMPGameInstance& Settings)
	{
		return Settings.GetFloatSettingValue(ESettingsType::Video, BrightnessKey, 2.2f);
	}

	FIntPoint ReadResolution(UStalkerMPGameInstance& Settings)
	{
		const FString Resolution = Settings.GetStringSettingValue(ESettingsType::Video, ScreenResolutionKey, TEXT("NULL"));
		if (Resolution.Equals(TEXT("NULL")))
		{
			return FIntPoint(1024, 768);
		}

		// Older Video.cfg files contain decimal dimensions such as 1024.0x768.0.
		FString Width;
		FString Height;
		Resolution.Split(TEXT("x"), &Width, &Height);
		return FIntPoint(FCString::Atoi(*Width), FCString::Atoi(*Height));
	}

	int NormalizeFPSLimit(int Value)
	{
		return FPSLimitOptions.Contains(Value) ? Value : FPSLimit.DefaultValue;
	}

	int EffectiveFPSLimit(int Value, bool bMenuOrLobby)
	{
		const int Limit = NormalizeFPSLimit(Value);
		return bMenuOrLobby && (Limit == 0 || Limit > 60) ? 60 : Limit;
	}
}
