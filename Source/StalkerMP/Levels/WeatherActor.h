// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "Misc/Timecode.h"
#include "GameFramework/Actor.h"
#include "Curves/RichCurve.h"
#include "Components/TimelineComponent.h"

#include "WeatherActor.generated.h"

class UTextureCube;
class UStaticMeshComponent;
class USkyLightComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class USceneCaptureComponent2D;
class UParticleSystemComponent;
class UMaterialParameterCollection;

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
struct FGenerateWeatherData
{
	GENERATED_BODY()

public:

	UPROPERTY()
		FString LastWeatherType;

	// Keep the same transition on every peer, even if a client is behind a keyframe.
	UPROPERTY()
		TArray<FWeatherTimeOfDayData> TransitionKeys;

	UPROPERTY()
		TArray<FString> TransitionTypes;

	UPROPERTY()
		int StartTime = -1;

	UPROPERTY()
		int Seed = 0;

	UPROPERTY()
		FTimecode FinalTime;

	UPROPERTY()
		int SecondsForChange = 0;

	UPROPERTY()
		bool ForceNextDay = false;

	UPROPERTY()
		TArray<FString> AllowedWeathers;

};

USTRUCT()
struct FOverrideWeatherNormalData
{
	GENERATED_BODY()

public:

	UPROPERTY()
		int Seed = 0;
	
	UPROPERTY()
		TArray<FString> BetweenWeatherTypes;
	
	UPROPERTY()
		FTimecode StartTime;
	
	UPROPERTY()
		TArray<FTimecode> BetweenTimes;
	
	UPROPERTY()
		FTimecode EndTime;
	
	UPROPERTY()
		bool KeepSunMovement = false;

};

USTRUCT()
struct FOverrideWeatherSpecialData
{
	GENERATED_BODY()

public:

	UPROPERTY()
		int Seed = 0;
	
	UPROPERTY()
		FString WeatherType;
	
	UPROPERTY()
		FTimecode StartTime;
	
	UPROPERTY()
		FTimecode StartFullTime;
	
	UPROPERTY()
		FTimecode EndFullTime;
	
	UPROPERTY()
		FTimecode EndTime;

};

UCLASS()
class STALKERMP_API AWeatherActor : public AActor
{
	GENERATED_BODY()



// ------------------------------------------------------------------------- Constants --------------------------------------------------------------------------
		
	static const FString ALLOWED_WEATHERS_SETTING_KEY;
	static const FString DEFAULT_ALLOWED_WEATHERS;



// ------------------------------------------------------------------------- Function Overrides --------------------------------------------------------------------------

public:
	// Sets default values for this actor's properties
	AWeatherActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;




// ------------------------------------------------------------------------- Properties --------------------------------------------------------------------------

private:

	UPROPERTY()
		UMaterialInstanceDynamic* SkyMaterialDynamic;

	UPROPERTY()
		UTimelineComponent* ChangingWeatherTimeline;

	UPROPERTY()
		UCurveFloat* ChangingTimeCurve;

	UPROPERTY()
		FGenerateWeatherData MissedGenerateWeatherRequest;

	UPROPERTY()
		FWeatherTimeOfDayData CurrentWeather;

	UPROPERTY()
		bool WeatherDataIsReady = false;

	UPROPERTY()
		float WeatherLerpValue = 0;

	bool bAdjustDaylight = false;

	UPROPERTY()
		FString CurrentWeatherType;

	UPROPERTY()
		FString NextWeatherType;

	UPROPERTY()
		FWeatherTimeOfDayData NextWeather;

	UPROPERTY()
		TArray<FString> AllowedWeathers;

	UPROPERTY()
		float CurrentTime;

	UPROPERTY(ReplicatedUsing = OnRep_TimelinePosition)
		// A client joining at position zero must still receive the initial notification.
		float TimelinePosition = -1;

	UPROPERTY()
		bool TimelinePositionReplicated = false;

	UPROPERTY(ReplicatedUsing = OnRep_TimelineLength)
		int TimelineLength = -1;

	UPROPERTY()
		bool TimelineLengthReplicated = false;

	UPROPERTY(ReplicatedUsing = OnRep_ChangingTimeRichCurve)
		FRichCurve ChangingTimeRichCurve;

	UPROPERTY()
		bool ChangingTimeRichCurveReplicated = false;

	UPROPERTY(ReplicatedUsing = OnRep_CurrentWeatherDatas)
		TArray<FWeatherTimeOfDayData> CurrentWeatherDatas;

	UPROPERTY()
		bool CurrentWeatherDatasReplicated = false;

	UPROPERTY(ReplicatedUsing = OnRep_CurrentWeatherTypes)
		TArray<FString> CurrentWeatherTypes;

	UPROPERTY()
		bool CurrentWeatherTypesReplicated = false;

	UPROPERTY()
		APlayerCameraManager* AttachedCamera;


protected:

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		USceneComponent* DefaultComponent;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		UStaticMeshComponent* SkyMesh;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		USkyLightComponent* SkyLight;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		UDirectionalLightComponent* SunLight;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		UExponentialHeightFogComponent* ExponentialHeightFog;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		UParticleSystemComponent* RainParticleSystem;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		USceneCaptureComponent2D* RainDepthCaptureComponent2D;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		UMaterialInterface* SkyMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		UMaterialParameterCollection* MaterialParameterCollection;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName CurrentSkyTextureParameterName = FName(TEXT("SkyCurrent"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName NextSkyTextureParameterName = FName(TEXT("SkyNext"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName SkyColorParameterName = FName(TEXT("SkyColor"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName SunLightColorParameterName = FName(TEXT("SunLightColor"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName SunLightIntensityParameterName = FName(TEXT("SunLightIntensity"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName LerpParameterName = FName(TEXT("SkyLerp"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName SunLightVectorParameterName = FName(TEXT("SunLightVector"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName WetnessParameterName = FName(TEXT("Wetness"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName WindIntensityParameterName = FName(TEXT("WindIntensity"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName RainColorParameterName = FName(TEXT("RainColor"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName RainIntensityParameterName = FName(TEXT("RainIntensity"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName RainVelocityParameterName = FName(TEXT("RainVelocity"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName RainEmitterLocationParameterName = FName(TEXT("RainEmitterLocation"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TMap<FString, FNormalWeatherTypeData> Weathers;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TMap<FString, FSpecialWeatherTypeData> SpecialWeathers;




// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

private:

	UFUNCTION()
		void OnRep_TimelinePosition();

	UFUNCTION()
		void OnRep_TimelineLength();

	UFUNCTION()
		void OnRep_ChangingTimeRichCurve();

	UFUNCTION()
		void OnRep_CurrentWeatherDatas();

	UFUNCTION()
		void OnRep_CurrentWeatherTypes();

	UFUNCTION()
		bool IsEverythingReplicated();

	UFUNCTION()
		void OnEverythingReplicated();

	UFUNCTION()
		void ApplyCurrentWeatherTimeline(float Val);

	void AdjustDaylight(FWeatherTimeOfDayData& Weather) const;

	UFUNCTION()
		FString CalculateNextWeatherType(FRandomStream &RandomStream, const TArray<FString> &TheAllowedWeathers);

	UFUNCTION()
		FWeatherTimeOfDayData FindWeatherData(FTimecode Time, FString WeatherType);

	UFUNCTION()
		FWeatherTimeOfDayData FindNextWeatherData(FTimecode Time, FString WeatherType);

	UFUNCTION()
		FWeatherTimeOfDayData LerpWeather(FWeatherTimeOfDayData& WeatherBefore, FWeatherTimeOfDayData& WeatherAfter, FTimecode Time);

	UFUNCTION()
		FWeatherTimeOfDayData LerpWeatherF(FWeatherTimeOfDayData& WeatherBefore, FWeatherTimeOfDayData& WeatherAfter, float Time);

	UFUNCTION()
		void ValidateAndFixTimecode(FTimecode& Timecode);

	UFUNCTION()
		void ValidateAndFixCurrentWeatherDatas();

	UFUNCTION()
		float CalculateWeatherLerp(FTimecode StartTime, FTimecode EndTime, FTimecode Time);

	UFUNCTION()
		float CalculateWeatherLerpF(FTimecode StartTime, FTimecode EndTime, float Time);

	UFUNCTION(NetMulticast, Reliable)
		void Multicast_GenerateWeather(FGenerateWeatherData GenerateWeatherData);

	UFUNCTION(NetMulticast, Reliable)
		void Multicast_OverrideWeatherNormal(FOverrideWeatherNormalData OverrideWeatherNormalData);

	UFUNCTION(NetMulticast, Reliable)
		void Multicast_OverrideWeatherSpecial(FOverrideWeatherSpecialData OverrideWeatherSpecialData);

	UFUNCTION()
		void DoOverrideWeather(int Seed, TArray<FWeatherTimeOfDayData> &WeathersToInsert, TArray<FString> &WeatherTypesToInsert, FTimecode StartTime, FTimecode EndTime, bool KeepSunMovement);


protected:

	UFUNCTION(BlueprintCallable)
		void Update(float Time, FWeatherTimeOfDayData WeatherData, FWeatherTimeOfDayData NextWeatherData);


public:

	UFUNCTION()
		FString GetCurrentWeatherType() { return CurrentWeatherType; }

	UFUNCTION()
		FString GetNextWeatherType() { return NextWeatherType; }

	UFUNCTION()
		float GetWeatherLerpValue() { return WeatherLerpValue; }

	UFUNCTION()
		int GetCurrentTime() { return CurrentTime; }

	UFUNCTION()
		float GetFogMaxOpacity();

	UFUNCTION()
		void SetFogMaxOpacity(float Opacity);

	UFUNCTION()
		TArray<FString> GetNormalWeatherTypes();

	UFUNCTION()
		TArray<FString> GetSpecialWeathersTypes();

	UFUNCTION()
		void SetAllowedWeathers(const TArray<FString> &TheAllowedWeathers);

	UFUNCTION()
		void AddTime(FTimecode Time, int SecondsForChange);

	void StartDayCycle(int32 DayLengthMinutes);

	UFUNCTION()
		void SetTimeOfDay(FTimecode FinalTime, int SecondsForChange, bool ForceNextDay);

	UFUNCTION()
		void OverrideWeatherNormal(const TArray<FString> &BetweenWeatherTypes, FTimecode StartTime, const TArray<FTimecode> &BetweenTimes, FTimecode EndTime, bool KeepSunMovement);

	UFUNCTION()
		void OverrideWeatherSpecial(FString WeatherType, FTimecode StartTime, FTimecode StartFullTime, FTimecode EndFullTime, FTimecode EndTime);

	UFUNCTION(NetMulticast, Reliable)
		void Multicast_PauseChangingWeather();

	UFUNCTION(NetMulticast, Reliable)
		void Multicast_ResumeChangingWeather();

	UFUNCTION()
		void AttachRainToCamera(APlayerCameraManager* CameraManager);


};
