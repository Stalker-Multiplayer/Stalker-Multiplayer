#pragma once

#include "CoreMinimal.h"

class UStalkerMPGameInstance;
class UWorld;

struct FVideoIntSetting
{
	const TCHAR* Key;
	int DefaultValue;
	int Min = 0;
	int Max = 1;

	int Normalize(int Value) const { return FMath::Clamp(Value, Min, Max); }

	int Read(UStalkerMPGameInstance& Settings) const;
};

namespace StalkerVideo
{
	// The screen mode and resolution are committed together by the Apply button.
	constexpr FVideoIntSetting FullscreenMode{ TEXT("FullscreenMode"), 1, 0, 2 };
	constexpr const TCHAR* ScreenResolutionKey = TEXT("ScreenResolution");
	constexpr const TCHAR* BrightnessKey = TEXT("Brightness");
	constexpr FVideoIntSetting FieldOfView{ TEXT("FieldOfView"), 90, 60, 120 };
	constexpr FVideoIntSetting ScreenPercentage{ TEXT("ScreenPercentage"), 100, 50, 100 };

	constexpr FVideoIntSetting AntialiasingMethod{ TEXT("AntialiasingMethod"), 2, 0, 2 };
	constexpr FVideoIntSetting AntialiasingQuality{ TEXT("AntialiasingQuality"), 2, 1, 4 };
	constexpr FVideoIntSetting EffectsQuality{ TEXT("EffectsQuality"), 2, 0, 4 };
	constexpr FVideoIntSetting PostProcessQuality{ TEXT("PostProcessQuality"), 2, 0, 4 };
	constexpr FVideoIntSetting ShadowQuality{ TEXT("ShadowQuality"), 2, 0, 4 };
	constexpr FVideoIntSetting TextureQuality{ TEXT("TextureQuality"), 2, 0, 4 };
	constexpr FVideoIntSetting AmbientOcclusion{ TEXT("AmbientOcclusion"), 1 };
	constexpr FVideoIntSetting Bloom{ TEXT("Bloom"), 1 };
	constexpr FVideoIntSetting Parallax{ TEXT("Parallax"), 0 };
	constexpr FVideoIntSetting FoliageDensity{ TEXT("FoliageDensity"), 4, 0, 4 };
	constexpr FVideoIntSetting FoliageDistance{ TEXT("FoliageDistance"), 2, 0, 4 };
	constexpr FVideoIntSetting ShowFPS{ TEXT("ShowFPS"), 0 };
	constexpr FVideoIntSetting FPSLimit{ TEXT("FPSLimit"), 0, 0, MAX_int32 };
	constexpr FVideoIntSetting VSync{ TEXT("VSync"), 0 };

	extern const TArray<int> FPSLimitOptions;
	float ReadBrightness(UStalkerMPGameInstance& Settings);
	FIntPoint ReadResolution(UStalkerMPGameInstance& Settings);
	int NormalizeFPSLimit(int Value);
	int EffectiveFPSLimit(int Value, bool bMenuOrLobby);
}
