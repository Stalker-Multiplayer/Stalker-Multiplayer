#pragma once

#include "CoreMinimal.h"

class UStalkerMPGameInstance;

struct FVideoIntSetting
{
	const TCHAR* Key;
	int DefaultValue;
	const TCHAR* ConsoleVariable = nullptr;

	int Read(UStalkerMPGameInstance& Settings) const;
};

namespace StalkerVideo
{
	// The screen mode and resolution are committed together by the Apply button.
	constexpr FVideoIntSetting FullscreenMode{ TEXT("FullscreenMode"), 1 };
	constexpr const TCHAR* ScreenResolutionKey = TEXT("ScreenResolution");
	constexpr const TCHAR* BrightnessKey = TEXT("Brightness");
	constexpr FVideoIntSetting FieldOfView{ TEXT("FieldOfView"), 90 };
	constexpr FVideoIntSetting ScreenPercentage{ TEXT("ScreenPercentage"), 100, TEXT("r.ScreenPercentage") };

	constexpr FVideoIntSetting AntialiasingMethod{ TEXT("AntialiasingMethod"), 1, TEXT("r.DefaultFeature.AntiAliasing") };
	constexpr FVideoIntSetting AntialiasingQuality{ TEXT("AntialiasingQuality"), 2, TEXT("sg.AntiAliasingQuality") };
	constexpr FVideoIntSetting EffectsQuality{ TEXT("EffectsQuality"), 2, TEXT("sg.EffectsQuality") };
	constexpr FVideoIntSetting PostProcessQuality{ TEXT("PostProcessQuality"), 2, TEXT("sg.PostProcessQuality") };
	constexpr FVideoIntSetting ShadowQuality{ TEXT("ShadowQuality"), 2, TEXT("sg.ShadowQuality") };
	constexpr FVideoIntSetting TextureQuality{ TEXT("TextureQuality"), 2, TEXT("sg.TextureQuality") };
	constexpr FVideoIntSetting AmbientOcclusion{ TEXT("AmbientOcclusion"), 1, TEXT("ShowFlag.ScreenSpaceAO") };
	constexpr FVideoIntSetting Bloom{ TEXT("Bloom"), 1, TEXT("ShowFlag.Bloom") };
	constexpr FVideoIntSetting Parallax{ TEXT("Parallax"), 0 };
	constexpr FVideoIntSetting FoliageDensity{ TEXT("FoliageDensity"), 4, TEXT("sg.FoliageQuality") };
	constexpr FVideoIntSetting FoliageDistance{ TEXT("FoliageDistance"), 2, TEXT("sg.ViewDistanceQuality") };
	constexpr FVideoIntSetting ShowFPS{ TEXT("ShowFPS"), 0 };
	constexpr FVideoIntSetting FPSLimit{ TEXT("FPSLimit"), 0 };
	constexpr FVideoIntSetting VSync{ TEXT("VSync"), 0 };

	// Apply scalability groups before their individual overrides.
	constexpr FVideoIntSetting AdvancedSettings[] = {
		AntialiasingMethod, AntialiasingQuality, EffectsQuality, PostProcessQuality, ShadowQuality,
		TextureQuality, AmbientOcclusion, Bloom, Parallax, FoliageDensity, FoliageDistance,
		ShowFPS, FPSLimit, VSync
	};

	extern const TArray<int> FPSLimitOptions;
	float ReadBrightness(UStalkerMPGameInstance& Settings);
	FIntPoint ReadResolution(UStalkerMPGameInstance& Settings);
	int NormalizeFPSLimit(int Value);
	int EffectiveFPSLimit(int Value, bool bMenuOrLobby);
}
