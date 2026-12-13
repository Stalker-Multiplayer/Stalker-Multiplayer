#include "StalkerMP/Levels/WeatherTimeline.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "StalkerMP/Levels/WeatherActor.h"
#include "StalkerMP/SMPFunctions.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeatherClockTest, "StalkerMP.Weather.Clock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWeatherClockTest::RunTest(const FString& Parameters)
{
	constexpr int32 Hour = USMPFunctions::SECONDS_IN_HOUR;
	const FTimecode Late = USMPFunctions::SecondsToTimecode(23 * Hour);
	const FTimecode Early = USMPFunctions::SecondsToTimecode(Hour);

	FRichCurve Clock;
	WeatherTimeline::BuildClockCurve(Clock, 23 * Hour, Hour, 20, true);
	TestEqual(TEXT("Clock resets at midnight"), Clock.Eval(10.f), 0.f);
	TestEqual(TEXT("Clock moves forward after midnight"), Clock.Eval(15.f), Hour * 0.5f);
	TestEqual(TEXT("Blend at midnight"), WeatherTimeline::Blend(Late, Early, 0.f), 0.5f);
	TestEqual(TEXT("Repeated key has no blend"), WeatherTimeline::Blend(Late, Late, 0.f), 0.f);
	WeatherTimeline::BuildClockCurve(Clock, Hour, 3 * Hour, 10, false);
	TestEqual(TEXT("Daytime interpolation"), Clock.Eval(5.f), 2.f * Hour);
	WeatherTimeline::BuildClockCurve(Clock, Hour, 7 * Hour, 1, false);
	TestEqual(TEXT("Instant change replaces previous clock"), Clock.Eval(0.f), 7.f * Hour);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeatherOverrideTest, "StalkerMP.Weather.Override",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWeatherOverrideTest::RunTest(const FString& Parameters)
{
	auto Key = [](int32 Hour, int32 Minute)
	{
		FWeatherTimeOfDayData Result;
		Result.StartTime = FTimecode(Hour, Minute, 0, 0, false);
		return Result;
	};
	TArray<FWeatherTimeOfDayData> Special = { Key(0, 0), Key(0, 5), Key(0, 10) };
	TestTrue(TEXT("Special forecast fits the requested interval"),
		WeatherTimeline::ScaleSpecialWeather(Special, Key(23, 30).StartTime, Key(0, 30).StartTime));
	TestEqual(TEXT("Special forecast crosses midnight"), USMPFunctions::TimecodeToSeconds(Special[1].StartTime), 0);

	TArray<FWeatherTimeOfDayData> Forecast = { Key(22, 0), Key(23, 0), Key(0, 0), Key(1, 0), Key(2, 0) };
	TArray<FString> Types = { TEXT("clear"), TEXT("clear"), TEXT("clear"), TEXT("clear"), TEXT("clear") };
	WeatherTimeline::FOverride Override(Forecast, Types, Key(23, 0).StartTime, Special, Key(1, 0).StartTime);
	Override.Insert(Override.StartIndex, Key(23, 0), TEXT("start"));
	for (int32 Index = 0; Index < Special.Num(); ++Index)
	{
		Override.Insert(Override.MiddleIndices[Index], Special[Index], TEXT("special"));
	}
	Override.Insert(Override.EndIndex, Key(1, 0), TEXT("end"));

	TestEqual(TEXT("Endpoints replace existing keys"), Forecast.Num(), 7);
	TestEqual(TEXT("Forecast types stay aligned"), FString::Join(Types, TEXT(",")),
		FString(TEXT("clear,start,special,special,special,end,clear")));
	TArray<int32> Times;
	for (const FWeatherTimeOfDayData& Entry : Forecast)
	{
		Times.Add(USMPFunctions::TimecodeToSeconds(Entry.StartTime) / 60);
	}
	const TArray<int32> ExpectedMinutes = { 1320, 1380, 1410, 0, 30, 60, 120 };
	TestTrue(TEXT("Sorted through midnight with unchanged surrounding keys"), Times == ExpectedMinutes);

	TArray<FWeatherTimeOfDayData> ShortForecast = { Key(0, 0), Key(1, 0), Key(2, 0) };
	TArray<FString> ShortTypes = { TEXT("clear"), TEXT("clear"), TEXT("clear") };
	const TArray<FWeatherTimeOfDayData> LastKey = { Key(2, 0) };
	WeatherTimeline::FOverride Tail(ShortForecast, ShortTypes, Key(0, 0).StartTime, LastKey, Key(3, 0).StartTime);
	TestEqual(TEXT("Exhausted forecast skips interpolation"), Tail.MiddleIndices[0], ShortForecast.Num());
	Tail.Insert(Tail.StartIndex, Key(0, 0), TEXT("start"));
	Tail.Insert(Tail.MiddleIndices[0], LastKey[0], TEXT("special"));
	Tail.Insert(Tail.EndIndex, Key(3, 0), TEXT("end"));
	TestEqual(TEXT("Extend forecast beyond its last key"), FString::Join(ShortTypes, TEXT(",")), FString(TEXT("start,special,end")));
	return true;
}
#endif
