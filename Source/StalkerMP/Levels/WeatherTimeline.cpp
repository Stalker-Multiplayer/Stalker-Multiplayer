#include "WeatherTimeline.h"

#include "StalkerMP/Levels/WeatherActor.h"
#include "StalkerMP/SMPFunctions.h"

namespace WeatherTimeline
{
	void BuildClockCurve(FRichCurve& Curve, float Start, int32 End, int32 Duration, bool bNextDay)
	{
		Curve = FRichCurve();
		if (Duration <= 1)
		{
			Curve.AddKey(0.f, End);
			return;
		}

		FKeyHandle Handle = Curve.AddKey(0.f, Start);
		Curve.SetKeyInterpMode(Handle, RCIM_Linear);
		if (bNextDay)
		{
			const float Remaining = USMPFunctions::SECONDS_IN_DAY - Start;
			const float Midnight = (Remaining / (Remaining + End)) * Duration;
			// Hold 24:00 until the reset instead of playing the day backwards.
			Handle = Curve.AddKey(Midnight - 0.01f, USMPFunctions::SECONDS_IN_DAY);
			if (End != 0)
			{
				Curve.SetKeyInterpMode(Handle, RCIM_Constant);
				Handle = Curve.AddKey(Midnight, 0.f);
				Curve.SetKeyInterpMode(Handle, RCIM_Linear);
			}
		}
		Handle = Curve.AddKey(Duration, End);
		Curve.SetKeyInterpMode(Handle, RCIM_Linear);
	}

	float Blend(FTimecode Start, FTimecode End, float Time)
	{
		const int32 StartSeconds = USMPFunctions::TimecodeToSeconds(Start);
		int32 EndSeconds = USMPFunctions::TimecodeToSeconds(End);
		float Elapsed = Time - StartSeconds;
		if (Elapsed < 0.f)
		{
			Elapsed += USMPFunctions::SECONDS_IN_DAY;
		}
		if (EndSeconds < StartSeconds)
		{
			EndSeconds += USMPFunctions::SECONDS_IN_DAY;
		}
		return EndSeconds == StartSeconds ? 0.f : Elapsed / (EndSeconds - StartSeconds);
	}

	bool ScaleSpecialWeather(TArray<FWeatherTimeOfDayData>& Keys, FTimecode Start, FTimecode End)
	{
		const int32 Span = Keys.Num() ? USMPFunctions::TimecodeToSeconds(Keys.Last().StartTime) : 0;
		if (Span <= 0)
		{
			return false;
		}

		const int32 StartSeconds = USMPFunctions::TimecodeToSeconds(Start);
		int32 Duration = USMPFunctions::TimecodeToSeconds(End) - StartSeconds;
		if (Duration < 0)
		{
			Duration += USMPFunctions::SECONDS_IN_DAY;
		}
		const float Scale = static_cast<float>(Duration) / Span;
		for (FWeatherTimeOfDayData& Key : Keys)
		{
			const int32 Offset = static_cast<int32>(USMPFunctions::TimecodeToSeconds(Key.StartTime) * Scale);
			Key.StartTime = USMPFunctions::SecondsToTimecode(StartSeconds + Offset);
		}
		return true;
	}

	FOverride::FOverride(TArray<FWeatherTimeOfDayData>& InKeys, TArray<FString>& InTypes,
		FTimecode Start, const TArray<FWeatherTimeOfDayData>& Middle, FTimecode End)
		: Keys(InKeys), Types(InTypes)
	{
		check(Keys.Num() >= 2 && Keys.Num() == Types.Num());

		// Compare on a continuous clock across midnight without modifying replicated times.
		TArray<int32> Times;
		Times.Reserve(Keys.Num());
		int32 DayOffset = 0;
		for (const FWeatherTimeOfDayData& Key : Keys)
		{
			const int32 Seconds = USMPFunctions::TimecodeToSeconds(Key.StartTime);
			if (Times.Num() && Seconds < Times.Last())
			{
				DayOffset = USMPFunctions::SECONDS_IN_DAY;
			}
			Times.Add(Seconds + DayOffset);
		}

		auto After = [](FTimecode Time, int32 Previous)
		{
			const int32 Seconds = USMPFunctions::TimecodeToSeconds(Time);
			return Seconds < Previous ? Seconds + USMPFunctions::SECONDS_IN_DAY : Seconds;
		};
		const int32 StartTime = After(Start, Times[0]);
		TArray<int32> MiddleTimes;
		for (const FWeatherTimeOfDayData& Key : Middle)
		{
			MiddleTimes.Add(After(Key.StartTime, MiddleTimes.Num() ? MiddleTimes.Last() : StartTime));
		}
		const int32 EndTime = After(End, MiddleTimes.Num() ? MiddleTimes.Last() : StartTime);

		// A boundary beyond the forecast gets its own slot, without an interpolation target.
		auto FindSlot = [&Times](int32 Time, int32 Fallback)
		{
			const int32 Index = Times.IndexOfByPredicate([Time](int32 Value) { return Value > Time; });
			return Index == INDEX_NONE ? Fallback : Index;
		};
		StartIndex = FindSlot(StartTime, Times.Num());
		for (int32 i = 0; i < MiddleTimes.Num(); ++i)
		{
			MiddleIndices.Add(FindSlot(MiddleTimes[i], StartIndex + i + 1));
		}
		EndIndex = FindSlot(EndTime, StartIndex + MiddleTimes.Num() + 1);

		int32 RemoveEnd = FMath::Min(EndIndex, Times.Num());
		if (RemoveEnd == EndIndex && RemoveEnd > StartIndex && Times[RemoveEnd - 1] == EndTime)
		{
			--RemoveEnd;
		}
		const int32 RemoveCount = RemoveEnd - StartIndex;
		if (RemoveCount > 0)
		{
			for (int32 i = 0; i < MiddleIndices.Num(); ++i)
			{
				for (int32 j = StartIndex; j < RemoveEnd; ++j)
				{
					if (Times[j] <= MiddleTimes[i])
					{
						--MiddleIndices[i];
					}
				}
			}
			Keys.RemoveAt(StartIndex, RemoveCount);
			Types.RemoveAt(StartIndex, RemoveCount);
			EndIndex -= RemoveCount;

			// Beyond the forecast, removing the last interpolation pair can leave a
			// synthetic middle slot without a predecessor. Append it instead.
			for (int32& Index : MiddleIndices)
			{
				if (Index <= 0)
				{
					Index = Keys.Num();
				}
			}
		}
	}

	void FOverride::Insert(int32 Index, const FWeatherTimeOfDayData& Key, const FString& Type)
	{
		Index = FMath::Min(Index + AddedKeys, Keys.Num());
		if (Index > 0 && USMPFunctions::TimecodeToSeconds(Keys[Index - 1].StartTime) == USMPFunctions::TimecodeToSeconds(Key.StartTime))
		{
			Keys[Index - 1] = Key;
			Types[Index - 1] = Type;
			return;
		}

		Keys.Insert(Key, Index);
		Types.Insert(Type, Index);
		++AddedKeys;
	}
}
