#pragma once

#include "CoreMinimal.h"

class UStalkerMPGameInstance;
class UWorld;

struct FVideoIntSetting
{
	const TCHAR* Key;
	int DefaultValue;
	const TCHAR* ConsoleVariable = nullptr;
	int Min = 0;
	int Max = 1;

	int Normalize(int Value) const { return FMath::Clamp(Value, Min, Max); }

	int Read(UStalkerMPGameInstance& Settings) const;
};

namespace StalkerVideo
{
	// The screen mode and resolution are committed together by the Apply button.
	constexpr FVideoIntSetting FullscreenMode{ TEXT("FullscreenMode"), 1, nullptr, 0, 2 };
	constexpr const TCHAR* ScreenResolutionKey = TEXT("ScreenResolution");
	constexpr const TCHAR* BrightnessKey = TEXT("Brightness");
	constexpr FVideoIntSetting FieldOfView{ TEXT("FieldOfView"), 90, nullptr, 60, 120 };
	constexpr FVideoIntSetting ScreenPercentage{ TEXT("ScreenPercentage"), 100, TEXT("r.ScreenPercentage"), 50, 100 };

	constexpr FVideoIntSetting AntialiasingMethod{ TEXT("AntialiasingMethod"), 2, TEXT("r.AntiAliasingMethod"), 0, 2 };
	constexpr FVideoIntSetting AntialiasingQuality{ TEXT("AntialiasingQuality"), 2, TEXT("sg.AntiAliasingQuality"), 1, 4 };
	constexpr FVideoIntSetting EffectsQuality{ TEXT("EffectsQuality"), 2, TEXT("sg.EffectsQuality"), 0, 4 };
	constexpr FVideoIntSetting PostProcessQuality{ TEXT("PostProcessQuality"), 2, TEXT("sg.PostProcessQuality"), 0, 4 };
	constexpr FVideoIntSetting ShadowQuality{ TEXT("ShadowQuality"), 2, TEXT("sg.ShadowQuality"), 0, 4 };
	constexpr FVideoIntSetting TextureQuality{ TEXT("TextureQuality"), 2, TEXT("sg.TextureQuality"), 0, 4 };
	constexpr FVideoIntSetting AmbientOcclusion{ TEXT("AmbientOcclusion"), 1, TEXT("ShowFlag.ScreenSpaceAO") };
	constexpr FVideoIntSetting Bloom{ TEXT("Bloom"), 1, TEXT("ShowFlag.Bloom") };
	constexpr FVideoIntSetting Parallax{ TEXT("Parallax"), 0 };
	constexpr FVideoIntSetting FoliageDensity{ TEXT("FoliageDensity"), 4, TEXT("sg.FoliageQuality"), 0, 4 };
	constexpr FVideoIntSetting FoliageDistance{ TEXT("FoliageDistance"), 2, TEXT("sg.ViewDistanceQuality"), 0, 4 };
	constexpr FVideoIntSetting ShowFPS{ TEXT("ShowFPS"), 0 };
	constexpr FVideoIntSetting FPSLimit{ TEXT("FPSLimit"), 0, nullptr, 0, MAX_int32 };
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
	void ApplyDisplayMode(UWorld* World, int WindowMode, FIntPoint Resolution, bool bSave);
	int NormalizeFPSLimit(int Value);
	int EffectiveFPSLimit(int Value, bool bMenuOrLobby);
}
