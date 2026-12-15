#pragma once

#include "WeatherTypes.h"

namespace WeatherTimeline
{
	bool IsTimeOfDay(FTimecode Time);
	int32 AtOrAfter(int32 Origin, FTimecode Time);

	// A day's profile is strictly ordered. At least two distinct times are needed for a blend.
	bool IsUsable(const FNormalWeatherTypeData& Profile);
	const FWeatherTimeOfDayData& At(const FNormalWeatherTypeData& Profile, int32 Second);

	// With no previous sample or zero duration the clock starts at the requested time.
	FWeatherForecast BeginForecast(const FWeatherForecast& Previous, int32 CurrentIndex, int32 CurrentSecond,
		int32 FinalSecond, int32 SecondsForChange, bool bForceNextDay = false);

	// Extend preserved transition keys far enough to bracket the last second of the forecast.
	bool Generate(FWeatherForecast& Forecast, const TMap<FString, FNormalWeatherTypeData>& Profiles,
		const TArray<FString>& AllowedTypes);

	bool GetKeySeconds(const FWeatherForecast& Forecast, TArray<int32>& OutSeconds);
	double TimeAt(const FWeatherForecast& Forecast, double ServerTime);
	int32 FindInterval(const TArray<int32>& KeySeconds, double Second);
	float Blend(FTimecode Start, FTimecode End, float Time);
	bool ScaleSpecialWeather(TArray<FWeatherTimeOfDayData>& Keys, FTimecode Start, FTimecode End);

	// Insert an override only after resolving all boundary values against the original forecast.
	bool Replace(FWeatherForecast& Forecast, const TArray<int32>& KeySeconds, const TArray<FWeatherForecastKey>& Replacement);
}
