#include "StalkerGameUserSettings.h"

#include "StalkerMP/Settings/VideoSettings.h"
#include "StalkerMP/StalkerMPGameInstance.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace
{
	void SetConsoleVarInt(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			CVar->Set(Value, ECVF_SetByGameSetting);
		}
	}

	void SetConsoleVarFloat(const TCHAR* Name, float Value)
	{
		if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			CVar->Set(Value, ECVF_SetByGameSetting);
		}
	}
}

UStalkerGameUserSettings::UStalkerGameUserSettings(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

UStalkerGameUserSettings* UStalkerGameUserSettings::GetStalkerGameUserSettings()
{
	return GEngine ? Cast<UStalkerGameUserSettings>(GEngine->GetGameUserSettings()) : nullptr;
}

void UStalkerGameUserSettings::SetToDefaults()
{
	Super::SetToDefaults();

	// Project UE 5.9 defaults: High preset (2) with TSR and Volumetric Clouds (no cloud shadows).
	Super::SetOverallScalabilityLevel(2);
	SetResolutionScaleValueEx(100.0f);
	SetVSyncEnabled(false);
	SetFrameRateLimit(0.0f);

	AntiAliasingMethod = 4;
	FieldOfView = 90;
	Brightness = 2.2f;
	VolumetricCloudsQuality = 1;
	bAmbientOcclusion = true;
	bBloom = true;
	bParallax = false;
	bShowFPS = false;
}

void UStalkerGameUserSettings::SetOverallScalabilityLevel(int32 Value)
{
	// Preserve user's explicit Resolution Scale (r.ScreenPercentage) when switching quality presets.
	const float PreviousResolutionScale = ScalabilityQuality.ResolutionQuality;
	Super::SetOverallScalabilityLevel(Value);
	if (PreviousResolutionScale >= 50.0f && PreviousResolutionScale <= 100.0f)
	{
		ScalabilityQuality.ResolutionQuality = PreviousResolutionScale;
	}

	// Keep VolumetricCloudsQuality aligned with DefaultScalability.ini tiers when a preset is selected.
	if (Value <= 1)
	{
		VolumetricCloudsQuality = 0;
	}
	else if (Value == 2)
	{
		VolumetricCloudsQuality = 1;
	}
	else
	{
		VolumetricCloudsQuality = 2;
	}
}

int32 UStalkerGameUserSettings::GetOverallScalabilityLevel() const
{
	const int32 Target = ScalabilityQuality.ViewDistanceQuality;
	const bool bUniform =
		ScalabilityQuality.AntiAliasingQuality == Target &&
		ScalabilityQuality.ShadowQuality == Target &&
		ScalabilityQuality.GlobalIlluminationQuality == Target &&
		ScalabilityQuality.ReflectionQuality == Target &&
		ScalabilityQuality.PostProcessQuality == Target &&
		ScalabilityQuality.TextureQuality == Target &&
		ScalabilityQuality.EffectsQuality == Target &&
		ScalabilityQuality.FoliageQuality == Target &&
		ScalabilityQuality.ShadingQuality == Target;

	return bUniform ? Target : -1;
}

void UStalkerGameUserSettings::ApplyNonResolutionSettings()
{
	Super::ApplyNonResolutionSettings();
	ApplyProjectCVars();
	ApplyEffectiveFrameRateLimit();
	OnVideoSettingsApplied.Broadcast(*this);
}

void UStalkerGameUserSettings::ApplyAllSettings(UWorld* World, bool bCheckForCommandLineOverrides, bool bSaveToDisk)
{
	ApplyNonResolutionSettings();

	if (World && !World->IsPlayInEditor() && ResolutionSizeX > 0 && ResolutionSizeY > 0)
	{
		ApplyResolutionSettings(bCheckForCommandLineOverrides);
	}

	if (bSaveToDisk && !bUsingSettingsOverlay)
	{
		SaveSettings();
	}
}

void UStalkerGameUserSettings::ApplyProjectCVars()
{
	SetConsoleVarInt(TEXT("r.AntiAliasingMethod"), NormalizeAntiAliasingMethod(AntiAliasingMethod));
	SetConsoleVarFloat(TEXT("r.gamma"), FMath::Clamp(Brightness, 0.5f, 5.0f));
	SetConsoleVarInt(TEXT("ShowFlag.ScreenSpaceAO"), bAmbientOcclusion ? 1 : 0);
	SetConsoleVarInt(TEXT("ShowFlag.Bloom"), bBloom ? 1 : 0);

	// Apply explicit Volumetric Clouds override after sg.EffectsQuality has been applied by Super.
	const int32 CloudsTier = FMath::Clamp(VolumetricCloudsQuality, 0, 2);
	SetConsoleVarInt(TEXT("r.VolumetricCloud"), CloudsTier > 0 ? 1 : 0);
	SetConsoleVarInt(TEXT("r.VolumetricCloud.ShadowMap"), CloudsTier >= 2 ? 1 : 0);
}

void UStalkerGameUserSettings::ApplyEffectiveFrameRateLimit()
{
	const int32 EffectiveLimit = StalkerVideo::EffectiveFPSLimit(GetFPSLimitInt(), bMenuOrLobbyFPSCap);
	SetConsoleVarFloat(TEXT("t.MaxFPS"), static_cast<float>(EffectiveLimit));
}

void UStalkerGameUserSettings::SetMenuOrLobbyFPSCapActive(bool bInMenuOrLobby)
{
	if (bMenuOrLobbyFPSCap != bInMenuOrLobby)
	{
		bMenuOrLobbyFPSCap = bInMenuOrLobby;
	}
	ApplyEffectiveFrameRateLimit();
}

int32 UStalkerGameUserSettings::NormalizeAntiAliasingMethod(int32 Value, bool bFromLegacyVideoCfg)
{
	if (bFromLegacyVideoCfg && Value == 2)
	{
		return 4; // Legacy Video.cfg mapped 2 -> TSR (4)
	}
	switch (Value)
	{
	case 0:
	case 1:
	case 2:
	case 4:
		return Value;
	default:
		return 4;
	}
}

void UStalkerGameUserSettings::SetAntiAliasingMethod(int32 InMethod)
{
	AntiAliasingMethod = NormalizeAntiAliasingMethod(InMethod);
}

void UStalkerGameUserSettings::SetFieldOfView(int32 InFOV)
{
	FieldOfView = StalkerVideo::FieldOfView.Normalize(InFOV);
}

void UStalkerGameUserSettings::SetBrightness(float InBrightness)
{
	Brightness = FMath::Clamp(InBrightness, 0.5f, 5.0f);
}

void UStalkerGameUserSettings::SetVolumetricCloudsQuality(int32 InQuality)
{
	VolumetricCloudsQuality = FMath::Clamp(InQuality, 0, 2);
}

void UStalkerGameUserSettings::SetAmbientOcclusionEnabled(bool bEnabled)
{
	bAmbientOcclusion = bEnabled;
}

void UStalkerGameUserSettings::SetBloomEnabled(bool bEnabled)
{
	bBloom = bEnabled;
}

void UStalkerGameUserSettings::SetParallaxEnabled(bool bEnabled)
{
	bParallax = bEnabled;
}

void UStalkerGameUserSettings::SetShowFPSEnabled(bool bEnabled)
{
	bShowFPS = bEnabled;
}

int32 UStalkerGameUserSettings::GetScreenPercentageInt() const
{
	return FMath::Clamp(FMath::RoundToInt(GetResolutionScaleNormalized() * 100.0f), 50, 100);
}

void UStalkerGameUserSettings::SetScreenPercentageInt(int32 Percentage)
{
	const int32 Clamped = StalkerVideo::ScreenPercentage.Normalize(Percentage);
	SetResolutionScaleValueEx(static_cast<float>(Clamped));
}

int32 UStalkerGameUserSettings::GetFPSLimitInt() const
{
	return StalkerVideo::NormalizeFPSLimit(FMath::RoundToInt(GetFrameRateLimit()));
}

void UStalkerGameUserSettings::SetFPSLimitInt(int32 Limit)
{
	SetFrameRateLimit(static_cast<float>(StalkerVideo::NormalizeFPSLimit(Limit)));
}

bool UStalkerGameUserSettings::ImportLegacyVideoSettings(UStalkerMPGameInstance& Settings, bool bForceOverlay)
{
	bUsingSettingsOverlay = bForceOverlay;

	if (!bForceOverlay && bMigratedFromLegacyVideoCfg)
	{
		return false;
	}

	if (!Settings.HasAnySettings(ESettingsType::Video))
	{
		return false;
	}

	if (bForceOverlay)
	{
		// Start from deterministic project defaults before applying benchmark/test Video.cfg overlay.
		SetToDefaults();
	}

	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::FullscreenMode.Key))
	{
		SetFullscreenMode(EWindowMode::ConvertIntToWindowMode(StalkerVideo::FullscreenMode.Read(Settings)));
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::ScreenResolutionKey))
	{
		SetScreenResolution(StalkerVideo::ReadResolution(Settings));
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::ScreenPercentage.Key))
	{
		SetScreenPercentageInt(StalkerVideo::ScreenPercentage.Read(Settings));
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::BrightnessKey))
	{
		SetBrightness(StalkerVideo::ReadBrightness(Settings));
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::FieldOfView.Key))
	{
		SetFieldOfView(StalkerVideo::FieldOfView.Read(Settings));
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::AntialiasingMethod.Key))
	{
		const int32 RawAA = Settings.GetIntSettingValue(ESettingsType::Video, StalkerVideo::AntialiasingMethod.Key, 4);
		SetAntiAliasingMethod(NormalizeAntiAliasingMethod(RawAA, true));
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::AntialiasingQuality.Key))
	{
		SetAntiAliasingQuality(StalkerVideo::AntialiasingQuality.Read(Settings));
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::EffectsQuality.Key))
	{
		const int32 Effects = StalkerVideo::EffectsQuality.Read(Settings);
		SetVisualEffectQuality(Effects);
		if (!Settings.HasSetting(ESettingsType::Video, TEXT("GlobalIlluminationQuality")))
		{
			SetGlobalIlluminationQuality(Effects);
		}
		if (!Settings.HasSetting(ESettingsType::Video, TEXT("ReflectionQuality")))
		{
			SetReflectionQuality(Effects);
		}
		if (!Settings.HasSetting(ESettingsType::Video, TEXT("VolumetricCloudsQuality")))
		{
			SetVolumetricCloudsQuality(Effects <= 1 ? 0 : (Effects == 2 ? 1 : 2));
		}
	}
	if (Settings.HasSetting(ESettingsType::Video, TEXT("GlobalIlluminationQuality")))
	{
		SetGlobalIlluminationQuality(FMath::Clamp(Settings.GetIntSettingValue(ESettingsType::Video, TEXT("GlobalIlluminationQuality"), 2), 0, 4));
	}
	if (Settings.HasSetting(ESettingsType::Video, TEXT("ReflectionQuality")))
	{
		SetReflectionQuality(FMath::Clamp(Settings.GetIntSettingValue(ESettingsType::Video, TEXT("ReflectionQuality"), 2), 0, 4));
	}
	if (Settings.HasSetting(ESettingsType::Video, TEXT("ShadingQuality")))
	{
		SetShadingQuality(FMath::Clamp(Settings.GetIntSettingValue(ESettingsType::Video, TEXT("ShadingQuality"), 2), 0, 4));
	}
	if (Settings.HasSetting(ESettingsType::Video, TEXT("VolumetricCloudsQuality")))
	{
		SetVolumetricCloudsQuality(Settings.GetIntSettingValue(ESettingsType::Video, TEXT("VolumetricCloudsQuality"), 1));
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::PostProcessQuality.Key))
	{
		SetPostProcessingQuality(StalkerVideo::PostProcessQuality.Read(Settings));
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::ShadowQuality.Key))
	{
		SetShadowQuality(StalkerVideo::ShadowQuality.Read(Settings));
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::TextureQuality.Key))
	{
		SetTextureQuality(StalkerVideo::TextureQuality.Read(Settings));
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::AmbientOcclusion.Key))
	{
		SetAmbientOcclusionEnabled(StalkerVideo::AmbientOcclusion.Read(Settings) > 0);
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::Bloom.Key))
	{
		SetBloomEnabled(StalkerVideo::Bloom.Read(Settings) > 0);
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::Parallax.Key))
	{
		SetParallaxEnabled(StalkerVideo::Parallax.Read(Settings) != 0);
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::FoliageDensity.Key))
	{
		SetFoliageQuality(StalkerVideo::FoliageDensity.Read(Settings));
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::FoliageDistance.Key))
	{
		SetViewDistanceQuality(StalkerVideo::FoliageDistance.Read(Settings));
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::ShowFPS.Key))
	{
		SetShowFPSEnabled(StalkerVideo::ShowFPS.Read(Settings) > 0);
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::FPSLimit.Key))
	{
		SetFPSLimitInt(StalkerVideo::FPSLimit.Read(Settings));
	}
	if (Settings.HasSetting(ESettingsType::Video, StalkerVideo::VSync.Key))
	{
		SetVSyncEnabled(StalkerVideo::VSync.Read(Settings) == 1);
	}

	if (!bForceOverlay)
	{
		bMigratedFromLegacyVideoCfg = true;
		SaveSettings();
	}

	return true;
}
