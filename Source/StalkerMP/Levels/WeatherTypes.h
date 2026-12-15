#pragma once

#include "CoreMinimal.h"
#include "Misc/Timecode.h"
#include "WeatherTypes.generated.h"

class UTextureCube;

USTRUCT(BlueprintType)
struct FWeatherTimeOfDayData
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FTimecode StartTime = FTimecode(-1, -1, -1, -1, false);

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		UTextureCube* SkyCubemap = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		float SunLightIntensity = 2.0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		FLinearColor SunLightColor = FLinearColor(1.0, 1.0, 1.0, 1.0);
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		float SunLongitude = -50;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		float SunAltitude = -115;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		float SkyLightIntensity = 20.0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		FLinearColor SkyLightColor = FLinearColor(1.0, 1.0, 1.0, 1.0);
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		FLinearColor SkyColor = FLinearColor(1.0, 1.0, 1.0, 1.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		float FogDensity = 0.01f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		float FogHeightFalloff = 0.5;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		FLinearColor FogColor = FLinearColor(0.60f, 0.73f, 1.00f, 1.00f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		float Wetness = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		float WindIntensity = 15.0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		FLinearColor RainColor = FLinearColor(0.68f, 0.64f, 0.60f, 1.00f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		int RainIntensity = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		FVector RainVelocity = FVector(0, 0, -1000);
};

USTRUCT(BlueprintType)
struct FNextPossibleWeather
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FString WeatherName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FString WeatherType;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		int Possibility = 10;

};

USTRUCT(BlueprintType)
struct FNormalWeatherTypeData
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TArray<FWeatherTimeOfDayData> Hours;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TArray<FNextPossibleWeather> NextPossibleWeathers;

};

USTRUCT(BlueprintType)
struct FSpecialWeatherTypeData
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TArray<FWeatherTimeOfDayData> Hours;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TArray<FString> WeatherTypes;

};

USTRUCT()
struct FWeatherForecastKey
{
	GENERATED_BODY()

	UPROPERTY()
	FString Type;

	UPROPERTY()
	FWeatherTimeOfDayData Data;

	// Server scheduling only. Clients interpolate the resulting keys as usual.
	bool bEndsOverride = false;
};

// One server-authored forecast. Clients can join at any point in its lifetime.
USTRUCT()
struct FWeatherForecast
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FWeatherForecastKey> Keys;

	UPROPERTY()
	double ServerStartTime = 0.0;

	UPROPERTY()
	int32 StartSecond = 0;

	// Continuous seconds from the start of the same day. May extend past midnight.
	UPROPERTY()
	int32 EndSecond = 0;

	UPROPERTY()
	int32 Duration = 0;

	UPROPERTY()
	int32 Seed = 0;
};
