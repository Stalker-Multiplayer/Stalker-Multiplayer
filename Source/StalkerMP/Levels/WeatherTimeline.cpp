#include "WeatherTimeline.h"

#include "Algo/BinarySearch.h"
#include "StalkerMP/SMPFunctions.h"

namespace WeatherTimeline
{
	static constexpr int32 Day = USMPFunctions::SECONDS_IN_DAY;

	bool IsTimeOfDay(FTimecode Time)
	{
		return Time.Hours >= 0 && Time.Hours < 24 && Time.Minutes >= 0 && Time.Minutes < 60
			&& Time.Seconds >= 0 && Time.Seconds < 60;
	}

	static int32 Seconds(const FWeatherTimeOfDayData& Data)
	{
		return USMPFunctions::TimecodeToSeconds(Data.StartTime);
	}

	static int32 Forward(int32 From, int32 To)
	{
		return (To - From + Day) % Day;
	}

	int32 AtOrAfter(int32 Origin, FTimecode Time)
	{
		// The first key may belong to the evening before the forecast starts.
		return Origin + Forward((Origin % Day + Day) % Day, USMPFunctions::TimecodeToSeconds(Time));
	}

	bool IsUsable(const FNormalWeatherTypeData& Profile)
	{
		int32 Previous = -1;
		for (const FWeatherTimeOfDayData& Key : Profile.Hours)
		{
			if (!IsTimeOfDay(Key.StartTime))
			{
				return false;
			}
			const int32 Time = Seconds(Key);
			if (Time <= Previous || Time >= Day)
			{
				return false;
			}
			Previous = Time;
		}
		int64 Total = 0;
		for (const FNextPossibleWeather& Option : Profile.NextPossibleWeathers)
		{
			if (Option.Possibility > 0) { Total += Option.Possibility; }
		}
		return Profile.Hours.Num() >= 2 && Total <= MAX_int32;
	}

	const FWeatherTimeOfDayData& At(const FNormalWeatherTypeData& Profile, int32 Second)
	{
		const int32 Next = Algo::UpperBoundBy(Profile.Hours, Second, Seconds);
		return Next == 0 ? Profile.Hours.Last() : Profile.Hours[Next - 1];
	}

	static int32 TransitionLength(const FWeatherForecast& Forecast, int32 CurrentIndex)
	{
		// Keep the blend already in view and any explicitly scheduled override. A change
		// of allowed profiles should replace the rest of the generated weather.
		if (CurrentIndex < 0 || CurrentIndex >= Forecast.Keys.Num() - 1)
		{
			return 0;
		}
		for (int32 Index = Forecast.Keys.Num() - 1; Index > CurrentIndex + 1; --Index)
		{
			if (Forecast.Keys[Index].bEndsOverride)
			{
				return Index - CurrentIndex + 1;
			}
		}
		return 2;
	}

	FWeatherForecast BeginForecast(const FWeatherForecast& Previous, int32 CurrentIndex, int32 CurrentSecond,
		int32 FinalSecond, int32 SecondsForChange, bool bForceNextDay)
	{
		FWeatherForecast Next;
		Next.Duration = FMath::Max(1, SecondsForChange);
		Next.StartSecond = Next.EndSecond = FinalSecond;
		const int32 Keep = SecondsForChange > 0 ? TransitionLength(Previous, CurrentIndex) : 0;
		if (Keep > 0)
		{
			Next.StartSecond = CurrentSecond;
			if (bForceNextDay || Next.EndSecond <= CurrentSecond)
			{
				Next.EndSecond += Day;
			}
			Next.Keys.Append(Previous.Keys.GetData() + CurrentIndex, Keep);
		}
		return Next;
	}

	static FString ChooseNext(FRandomStream& Random, const TMap<FString, FNormalWeatherTypeData>& Profiles,
		const TArray<FString>& Allowed, const FString& Current)
	{
		const FNormalWeatherTypeData* Profile = Profiles.Find(Current);
		if (Profile && IsUsable(*Profile))
		{
			int32 Total = 0;
			for (const FNextPossibleWeather& Option : Profile->NextPossibleWeathers)
			{
				if (Option.Possibility > 0 && Allowed.Contains(Option.WeatherType))
				{
					Total += Option.Possibility;
				}
			}
			int32 Draw = Random.RandHelper(Total);
			for (const FNextPossibleWeather& Option : Profile->NextPossibleWeathers)
			{
				if (Option.Possibility > 0 && Allowed.Contains(Option.WeatherType))
				{
					Draw -= Option.Possibility;
					if (Draw < 0)
					{
						return Option.WeatherType;
					}
				}
			}
		}
		return Allowed[Random.RandHelper(Allowed.Num())];
	}

	static int32 LastSecond(const FWeatherForecast& Forecast, TArray<int32>* OutSeconds)
	{
		if (!IsTimeOfDay(Forecast.Keys[0].StartTime))
		{
			return INDEX_NONE;
		}
		int32 Previous = USMPFunctions::TimecodeToSeconds(Forecast.Keys[0].StartTime);
		int32 Second = Previous > Forecast.StartSecond ? Previous - Day : Previous;
		if (OutSeconds)
		{
			OutSeconds->Add(Second);
		}
		for (int32 Index = 1; Index < Forecast.Keys.Num(); ++Index)
		{
			if (!IsTimeOfDay(Forecast.Keys[Index].StartTime))
			{
				return INDEX_NONE;
			}
			const int32 Next = USMPFunctions::TimecodeToSeconds(Forecast.Keys[Index].StartTime);
			const int32 Step = Forward(Previous, Next);
			if (Step == 0 || Second > MAX_int32 - Step)
			{
				return INDEX_NONE;
			}
			Second += Step;
			if (OutSeconds)
			{
				OutSeconds->Add(Second);
			}
			Previous = Next;
		}
		return Second;
	}

	bool Generate(FWeatherForecast& Forecast, const TMap<FString, FNormalWeatherTypeData>& Profiles,
		const TArray<FString>& AllowedTypes)
	{
		if (AllowedTypes.IsEmpty() || Forecast.StartSecond < 0 || Forecast.StartSecond >= Day
			|| Forecast.EndSecond < Forecast.StartSecond || Forecast.EndSecond > MAX_int32 - Day
			|| (!Forecast.Keys.IsEmpty() && !IsTimeOfDay(Forecast.Keys[0].StartTime)))
		{
			return false;
		}
		for (const FString& Type : AllowedTypes)
		{
			const FNormalWeatherTypeData* Profile = Profiles.Find(Type);
			if (!Profile || !IsUsable(*Profile))
			{
				return false;
			}
		}

		FRandomStream Random(Forecast.Seed);
		if (Forecast.Keys.IsEmpty())
		{
			FWeatherForecastKey& First = Forecast.Keys.AddDefaulted_GetRef();
			First.Type = AllowedTypes[Random.RandHelper(AllowedTypes.Num())];
			First.StartTime = At(Profiles.FindChecked(First.Type), Forecast.StartSecond).StartTime;
		}

		int32 Cursor = LastSecond(Forecast, nullptr);
		if (Forecast.Keys.Num() > 1 && Cursor <= Forecast.StartSecond)
		{
			return false;
		}
		while (Cursor <= Forecast.EndSecond)
		{
			const FString Type = ChooseNext(Random, Profiles, AllowedTypes, Forecast.Keys.Last().Type);
			const TArray<FWeatherTimeOfDayData>& Hours = Profiles.FindChecked(Type).Hours;
			const int32 Previous = USMPFunctions::TimecodeToSeconds(Forecast.Keys.Last().StartTime);
			const int32 Index = Algo::UpperBoundBy(Hours, Previous, Seconds);
			FWeatherForecastKey& Next = Forecast.Keys.AddDefaulted_GetRef();
			Next.Type = Type;
			Next.StartTime = Hours[Index == Hours.Num() ? 0 : Index].StartTime;
			// The next lookup always starts at the key just appended, even when profiles differ.
			Cursor += Forward(Previous, USMPFunctions::TimecodeToSeconds(Next.StartTime));
		}
		return true;
	}

	bool GetKeySeconds(const FWeatherForecast& Forecast, TArray<int32>& OutSeconds)
	{
		OutSeconds.Reset(Forecast.Keys.Num());
		return Forecast.StartSecond >= 0 && Forecast.StartSecond < Day && Forecast.EndSecond >= Forecast.StartSecond
			&& Forecast.Keys.Num() >= 2 && LastSecond(Forecast, &OutSeconds) > Forecast.EndSecond;
	}

	double TimeAt(const FWeatherForecast& Forecast, double ServerTime)
	{
		const double Alpha = Forecast.Duration > 0
			? FMath::Clamp((ServerTime - Forecast.ServerStartTime) / Forecast.Duration, 0.0, 1.0) : 1.0;
		return Forecast.StartSecond + Alpha * (Forecast.EndSecond - Forecast.StartSecond);
	}

	int32 FindInterval(const TArray<int32>& KeySeconds, double Second)
	{
		const int32 Next = Algo::UpperBound(KeySeconds, Second);
		return Next > 0 && Next < KeySeconds.Num() ? Next - 1 : INDEX_NONE;
	}

	float Blend(FTimecode Start, FTimecode End, float Time)
	{
		const int32 From = USMPFunctions::TimecodeToSeconds(Start);
		const int32 Span = Forward(From, USMPFunctions::TimecodeToSeconds(End));
		float Elapsed = Time - From;
		if (Elapsed < 0.f)
		{
			Elapsed += Day;
		}
		return Span == 0 ? 0.f : FMath::Clamp(Elapsed / Span, 0.f, 1.f);
	}

	bool ScaleSpecialWeather(TArray<FWeatherTimeOfDayData>& Keys, FTimecode Start, FTimecode End)
	{
		if (Keys.Num() < 2 || !IsTimeOfDay(Start) || !IsTimeOfDay(End))
		{
			return false;
		}
		int32 Span = -1;
		for (const FWeatherTimeOfDayData& Key : Keys)
		{
			if (!IsTimeOfDay(Key.StartTime) || Seconds(Key) <= Span) { return false; }
			Span = Seconds(Key);
		}
		const int32 From = USMPFunctions::TimecodeToSeconds(Start);
		const int32 Duration = Forward(From, USMPFunctions::TimecodeToSeconds(End));
		if (Duration == 0) { return false; }
		for (FWeatherTimeOfDayData& Key : Keys)
		{
			const int32 Offset = static_cast<int64>(Seconds(Key)) * Duration / Span;
			Key.StartTime = USMPFunctions::SecondsToTimecode(From + Offset);
		}
		return true;
	}

	bool Replace(FWeatherForecast& Forecast, const TArray<int32>& KeySeconds, const TArray<FWeatherForecastKey>& Replacement)
	{
		if (Replacement.Num() < 2 || KeySeconds.Num() != Forecast.Keys.Num() || KeySeconds.IsEmpty())
		{
			return false;
		}

		for (const FWeatherForecastKey& Key : Replacement)
		{
			if (!IsTimeOfDay(Key.StartTime)) { return false; }
		}
		const int32 From = AtOrAfter(KeySeconds[0], Replacement[0].StartTime);
		int32 To = From;
		TArray<FWeatherForecastKey> Keys;
		for (int32 Index = 0; Index < KeySeconds.Num() && KeySeconds[Index] < From; ++Index)
		{
			Keys.Add(Forecast.Keys[Index]);
		}
		for (int32 Index = 0; Index < Replacement.Num(); ++Index)
		{
			if (Index > 0)
			{
				const int32 Step = Forward(USMPFunctions::TimecodeToSeconds(Replacement[Index - 1].StartTime),
					USMPFunctions::TimecodeToSeconds(Replacement[Index].StartTime));
				if (Step == 0)
				{
					Keys.Last() = Replacement[Index];
					continue;
				}
				To += Step;
				if (To - From >= Day) { return false; }
			}
			Keys.Add(Replacement[Index]);
		}
		if (To == From)
		{
			return false;
		}
		Keys.Last().bEndsOverride = true;
		for (int32 Index = 0; Index < KeySeconds.Num(); ++Index)
		{
			if (KeySeconds[Index] > To)
			{
				Keys.Add(Forecast.Keys[Index]);
			}
		}

		Forecast.Keys = MoveTemp(Keys);
		return true;
	}
}
