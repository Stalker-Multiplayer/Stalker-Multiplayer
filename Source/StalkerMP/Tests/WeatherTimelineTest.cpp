#include "StalkerMP/Levels/WeatherTimeline.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "StalkerMP/SMPFunctions.h"

namespace WeatherTests
{
	constexpr int32 Hour = USMPFunctions::SECONDS_IN_HOUR;

	static FWeatherForecastKey Key(const TCHAR* Type, int32 Second)
	{
		FWeatherForecastKey Result;
		Result.Type = Type;
		Result.StartTime = USMPFunctions::SecondsToTimecode(Second);
		return Result;
	}

	static FWeatherTimeOfDayData HourData(int32 Second)
	{
		FWeatherTimeOfDayData Result;
		Result.StartTime = USMPFunctions::SecondsToTimecode(Second);
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeatherClockTest, "StalkerMP.Weather.Clock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWeatherClockTest::RunTest(const FString& Parameters)
{
	using namespace WeatherTests;
	FWeatherForecast Forecast;
	Forecast.ServerStartTime = 500.0;
	Forecast.StartSecond = 23 * Hour;
	Forecast.EndSecond = 25 * Hour;
	Forecast.Duration = 20;
	Forecast.Keys = { Key(TEXT("clear"), 23 * Hour), Key(TEXT("fog"), 25 * Hour), Key(TEXT("fog"), 26 * Hour) };

	TArray<int32> Times;
	TestTrue(TEXT("Clock crosses midnight"), WeatherTimeline::GetKeySeconds(Forecast, Times));
	TestEqual(TEXT("No extrapolation before clock sync"), WeatherTimeline::TimeAt(Forecast, 490.0), 23.0 * Hour);
	TestEqual(TEXT("Midnight on a continuous clock"), WeatherTimeline::TimeAt(Forecast, 510.0), 24.0 * Hour);
	TestEqual(TEXT("Clock advances after midnight"), WeatherTimeline::TimeAt(Forecast, 515.0), 24.5 * Hour);
	TestEqual(TEXT("Hold end while next snapshot is in flight"), WeatherTimeline::TimeAt(Forecast, 540.0), 25.0 * Hour);
	TestEqual(TEXT("At the exact end the next pair is available"), WeatherTimeline::FindInterval(Times, 25.0 * Hour), 1);
	const FTimecode Late = Forecast.Keys[0].StartTime;
	TestEqual(TEXT("Blend at midnight"), WeatherTimeline::Blend(Late, Forecast.Keys[1].StartTime, 0.f), 0.5f);
	TestEqual(TEXT("Repeated key has no blend"), WeatherTimeline::Blend(Late, Late, 0.f), 0.f);
	TestEqual(TEXT("The first key can be yesterday evening"), WeatherTimeline::AtOrAfter(-Hour, Late), -Hour);
	TestEqual(TEXT("Midnight follows yesterday evening"), WeatherTimeline::AtOrAfter(-Hour, USMPFunctions::SecondsToTimecode(0)), 0);
	TestEqual(TEXT("No double wrap for a later day"), WeatherTimeline::AtOrAfter(25 * Hour, Late), 47 * Hour);
	TestFalse(TEXT("Reject hours outside the clock before conversion"),
		WeatherTimeline::IsTimeOfDay(FTimecode(MAX_int32, 0, 0, 0, false)));
	TestFalse(TEXT("Reject invalid minute"), WeatherTimeline::IsTimeOfDay(FTimecode(11, 60, 0, 0, false)));

	const auto Instant = WeatherTimeline::BeginForecast(Forecast, 0, 23 * Hour, Hour, 0);
	TestEqual(TEXT("Zero seconds jumps immediately"), WeatherTimeline::TimeAt(Instant, 0.0), 1.0 * Hour);
	TestTrue(TEXT("A jump starts a new schedule"), Instant.Keys.IsEmpty());
	const auto Smooth = WeatherTimeline::BeginForecast(Forecast, 0, 23 * Hour, Hour, 1);
	TestEqual(TEXT("A one-second transition begins at the current time"), WeatherTimeline::TimeAt(Smooth, 0.0), 23.0 * Hour);
	TestEqual(TEXT("Halfway through a one-second transition"), WeatherTimeline::TimeAt(Smooth, 0.5), 24.0 * Hour);
	TestEqual(TEXT("A one-second transition reaches its target"), WeatherTimeline::TimeAt(Smooth, 1.0), 25.0 * Hour);

	Forecast.EndSecond = 24 * Hour;
	TestEqual(TEXT("A forecast ending at midnight never runs backwards"), WeatherTimeline::TimeAt(Forecast, 519.999), 24.0 * Hour - 0.18, 0.001);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeatherGenerationTest, "StalkerMP.Weather.Forecast",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWeatherGenerationTest::RunTest(const FString& Parameters)
{
	using namespace WeatherTests;
	TMap<FString, FNormalWeatherTypeData> Profiles;
	FNormalWeatherTypeData& Clear = Profiles.Add(TEXT("clear"));
	for (int32 Index = 0; Index < 24; ++Index)
	{
		Clear.Hours.Add(HourData(Index * Hour));
	}

	FWeatherForecast Forecast;
	Forecast.StartSecond = 12 * Hour;
	Forecast.EndSecond = 18 * Hour;
	Forecast.Duration = 60;
	Forecast.ServerStartTime = 100.0;
	Forecast.Keys = { Key(TEXT("clear"), 12 * Hour), Key(TEXT("clear"), 13 * Hour) };
	TArray<int32> Times;
	if (!TestTrue(TEXT("Generate after a preserved pair"), WeatherTimeline::Generate(Forecast, Profiles, {TEXT("clear")}))
		|| !TestTrue(TEXT("Every key advances the forecast"), WeatherTimeline::GetKeySeconds(Forecast, Times)))
	{
		return false;
	}
	for (int32 Minute = 0; Minute <= 360; ++Minute)
	{
		const double Now = WeatherTimeline::TimeAt(Forecast, 100.0 + Minute / 6.0);
		const int32 Index = WeatherTimeline::FindInterval(Times, Now);
		if (!TestEqual(TEXT("Joining at any minute selects the active hour"), Index, Minute / 60))
		{
			return false;
		}
	}
	TestEqual(TEXT("Late join needs no earlier ticks"), WeatherTimeline::FindInterval(Times, 15.5 * Hour), 3);
	TestEqual(TEXT("A clock correction can seek back"), WeatherTimeline::FindInterval(Times, 14.5 * Hour), 2);
	const auto Initial = WeatherTimeline::BeginForecast(Forecast, INDEX_NONE, 0, 12 * Hour, 60);
	TestTrue(TEXT("No transition before the first sample"), Initial.Keys.IsEmpty() && Initial.StartSecond == 12 * Hour);

	FNormalWeatherTypeData& Fog = Profiles.Add(TEXT("fog"));
	for (int32 Index = 0; Index < 24; ++Index)
	{
		Fog.Hours.Add(HourData(Index * Hour + 1800));
	}
	const int32 Last = WeatherTimeline::FindInterval(Times, Forecast.EndSecond);
	auto Next = WeatherTimeline::BeginForecast(Forecast, Last, Forecast.EndSecond, 0, 60);
	TestEqual(TEXT("A profile change keeps only the current blend"), Next.Keys.Num(), 2);
	if (!TestTrue(TEXT("Continue into a different schedule"), WeatherTimeline::Generate(Next, Profiles, {TEXT("fog")}))
		|| !TestTrue(TEXT("Bracket midnight with the next day"), WeatherTimeline::GetKeySeconds(Next, Times)))
	{
		return false;
	}
	TestEqual(TEXT("Next profile starts after the last preserved key"), Times[2], 19 * Hour + 1800);
	TestEqual(TEXT("Midnight has an interpolation target"), Times.Last(), 24 * Hour + 1800);
	TestEqual(TEXT("Before the first key use yesterday's last key"),
		USMPFunctions::TimecodeToSeconds(WeatherTimeline::At(Fog, 0).StartTime), 23 * Hour + 1800);

	Fog.NextPossibleWeathers.AddDefaulted_GetRef().Possibility = MAX_int32;
	Fog.NextPossibleWeathers.AddDefaulted_GetRef().Possibility = 1;
	TestFalse(TEXT("Reject overflowing transition weights"), WeatherTimeline::IsUsable(Fog));
	Fog.NextPossibleWeathers.Reset();
	Fog.Hours.Add(HourData(23 * Hour + 1800));
	TestFalse(TEXT("Reject a repeated profile key"), WeatherTimeline::IsUsable(Fog));
	Next.Keys[1] = Next.Keys[0];
	TestFalse(TEXT("Reject a repeated transition key"), WeatherTimeline::GetKeySeconds(Next, Times));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeatherOverrideTest, "StalkerMP.Weather.Override",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWeatherOverrideTest::RunTest(const FString& Parameters)
{
	using namespace WeatherTests;
	TArray<FWeatherTimeOfDayData> Special = { HourData(0), HourData(300), HourData(600) };
	TestFalse(TEXT("Reject empty special interval"), WeatherTimeline::ScaleSpecialWeather(Special,
		USMPFunctions::SecondsToTimecode(0), USMPFunctions::SecondsToTimecode(0)));
	TestTrue(TEXT("Special forecast fits the requested interval"), WeatherTimeline::ScaleSpecialWeather(Special,
		USMPFunctions::SecondsToTimecode(23 * Hour + 1800), USMPFunctions::SecondsToTimecode(1800)));
	TestEqual(TEXT("Special forecast crosses midnight"), USMPFunctions::TimecodeToSeconds(Special[1].StartTime), 0);

	FWeatherForecast Forecast;
	Forecast.StartSecond = 22 * Hour;
	Forecast.EndSecond = 25 * Hour;
	for (int32 Index = 22; Index <= 26; ++Index)
	{
		Forecast.Keys.Add(Key(TEXT("clear"), Index * Hour));
	}
	TArray<int32> Times;
	WeatherTimeline::GetKeySeconds(Forecast, Times);
	TArray<FWeatherForecastKey> Replacement = { Key(TEXT("start"), 23 * Hour) };
	for (const FWeatherTimeOfDayData& Data : Special)
	{
		FWeatherForecastKey& Entry = Replacement.AddDefaulted_GetRef();
		Entry.Type = TEXT("special");
		Entry.StartTime = Data.StartTime;
	}
	Replacement.Add(Key(TEXT("end"), Hour));
	TestTrue(TEXT("Override across midnight"), WeatherTimeline::Replace(Forecast, Times, Replacement));
	TestTrue(TEXT("Endpoints replace existing keys"), WeatherTimeline::GetKeySeconds(Forecast, Times));
	const TArray<int32> Expected = { 22 * Hour, 23 * Hour, 23 * Hour + 1800, 24 * Hour, 24 * Hour + 1800, 25 * Hour, 26 * Hour };
	TestTrue(TEXT("Sorted through midnight with unchanged surroundings"), Times == Expected);
	TestEqual(TEXT("Last key outside override preserved"), Forecast.Keys.Last().Type, FString(TEXT("clear")));
	TestEqual(TEXT("Keep the scheduled return to normal across a forecast boundary"),
		WeatherTimeline::BeginForecast(Forecast, 2, 23 * Hour + 1800, 3 * Hour, 60).Keys.Num(), 4);
	TestEqual(TEXT("Completed override no longer pins the schedule"),
		WeatherTimeline::BeginForecast(Forecast, 5, Hour, 3 * Hour, 60).Keys.Num(), 2);

	TestFalse(TEXT("Reject a second wrap"), WeatherTimeline::Replace(Forecast, Times,
		{ Key(TEXT("start"), 23 * Hour), Key(TEXT("middle"), Hour), Key(TEXT("end"), 0) }));
	TestFalse(TEXT("Reject coinciding boundaries"), WeatherTimeline::Replace(Forecast, Times,
		{ Key(TEXT("start"), 23 * Hour), Key(TEXT("end"), 23 * Hour) }));
	TestTrue(TEXT("Rejected changes leave the active forecast intact"),
		WeatherTimeline::GetKeySeconds(Forecast, Times) && Times == Expected);

	TestTrue(TEXT("Extend forecast beyond its last key"), WeatherTimeline::Replace(Forecast, Times,
		{ Key(TEXT("start"), 22 * Hour), Key(TEXT("special"), 26 * Hour), Key(TEXT("end"), 27 * Hour) }));
	TestTrue(TEXT("Extended keys remain usable"), WeatherTimeline::GetKeySeconds(Forecast, Times));
	TestEqual(TEXT("No unpaired data or duplicate endpoint"), Forecast.Keys.Num(), 3);
	return true;
}
#endif
