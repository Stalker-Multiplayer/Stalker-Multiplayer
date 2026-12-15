#include "VideoSettings.h"

#include "StalkerMP/StalkerMPGameInstance.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"

int FVideoIntSetting::Read(UStalkerMPGameInstance& Settings) const
{
	return Normalize(Settings.GetIntSettingValue(ESettingsType::Video, Key, DefaultValue));
}

namespace StalkerVideo
{
	const TArray<int> FPSLimitOptions = { 30, 60, 90, 120, 144, 165, 240, 0 };

	float ReadBrightness(UStalkerMPGameInstance& Settings)
	{
		return FMath::Clamp(Settings.GetFloatSettingValue(ESettingsType::Video, BrightnessKey, 2.2f), 0.5f, 5.f);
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
		const FIntPoint Size(FCString::Atoi(*Width), FCString::Atoi(*Height));
		return Size.X > 0 && Size.Y > 0 ? Size : FIntPoint(1024, 768);
	}

	void ApplyDisplayMode(UWorld* World, int WindowMode, FIntPoint Resolution, bool bSave)
	{
		UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
		if (!Settings || !World || World->IsPlayInEditor() || Resolution.X <= 0 || Resolution.Y <= 0)
		{
			return;
		}

		Settings->SetFullscreenMode(EWindowMode::ConvertIntToWindowMode(FullscreenMode.Normalize(WindowMode)));
		Settings->SetScreenResolution(Resolution);
		Settings->ApplyResolutionSettings(true);
		if (bSave)
		{
			Settings->ConfirmVideoMode();
			Settings->SaveSettings();
		}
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
