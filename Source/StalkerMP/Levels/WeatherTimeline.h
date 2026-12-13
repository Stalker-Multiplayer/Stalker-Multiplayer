#pragma once

#include "CoreMinimal.h"
#include "Misc/Timecode.h"

struct FWeatherTimeOfDayData;
struct FRichCurve;

namespace WeatherTimeline
{
	void BuildClockCurve(FRichCurve& Curve, float Start, int32 End, int32 Duration, bool bNextDay);
	float Blend(FTimecode Start, FTimecode End, float Time);
	bool ScaleSpecialWeather(TArray<FWeatherTimeOfDayData>& Keys, FTimecode Start, FTimecode End);

	// The actor interpolates the sun and endpoint values against the remaining forecast
	// before inserting the replacement keys. Both replicated arrays must stay aligned.
	struct FOverride
	{
		FOverride(TArray<FWeatherTimeOfDayData>& InKeys, TArray<FString>& InTypes,
			FTimecode Start, const TArray<FWeatherTimeOfDayData>& Middle, FTimecode End);

		void Insert(int32 Index, const FWeatherTimeOfDayData& Key, const FString& Type);

		int32 StartIndex = INDEX_NONE;
		TArray<int32> MiddleIndices;
		int32 EndIndex = INDEX_NONE;

	private:
		TArray<FWeatherTimeOfDayData>& Keys;
		TArray<FString>& Types;
		int32 AddedKeys = 0;
	};
}
