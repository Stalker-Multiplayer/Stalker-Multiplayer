#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeatherTypes.h"
#include "WeatherActor.generated.h"

class APlayerCameraManager;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USkyLightComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class USkyAtmosphereComponent;
class UVolumetricCloudComponent;
class UPostProcessComponent;
class UNiagaraComponent;
class UNiagaraSystem;
class UMaterialParameterCollection;

UCLASS()
class STALKERMP_API AWeatherActor : public AActor
{
	GENERATED_BODY()

	static const FString ALLOWED_WEATHERS_SETTING_KEY;
	static const FString DEFAULT_ALLOWED_WEATHERS;

public:
	AWeatherActor();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(ReplicatedUsing = OnRep_Forecast)
	FWeatherForecast Forecast;

	// Derived when a forecast arrives. Indexing never removes keys from replicated state.
	TArray<int32> KeySeconds;
	int32 CurrentIndex = INDEX_NONE;
	double CurrentTime = 0.0;
	float WeatherLerpValue = 0.f;
	TArray<FString> AllowedWeathers;
	FTimerHandle DayCycleTimer;
	int32 QuarterDayDuration = 0;
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> RainNiagaraComponent;

	FName RainSpawnRateParameterName = FName(TEXT("RainSpawnRate"));

	UPROPERTY()
	TWeakObjectPtr<APlayerCameraManager> AttachedCamera;

	// Cached render state so Update() does not dirty SkyAtmosphere/Lights/Fog every tick.
	bool bHasAppliedRenderState = false;
	FQuat LastSunRotation = FQuat::Identity;
	float LastSunIntensity = -1.f;
	FLinearColor LastSunColor = FLinearColor(-1.f, -1.f, -1.f, -1.f);
	float LastSkyIntensity = -1.f;
	FLinearColor LastSkyColor = FLinearColor(-1.f, -1.f, -1.f, -1.f);
	float LastFogDensity = -1.f;
	float LastFogHeightFalloff = -1.f;
	FLinearColor LastFogColor = FLinearColor(-1.f, -1.f, -1.f, -1.f);
	float LastOvercastWeight = -1.f;
	float LastBlowoutWeight = -1.f;
	float LastSunDiskVisibility = -1.f;
	float LastShadowAmount = -1.f;

	// Cached MaterialParameterCollection writes so Update() skips redundant updates.
	TWeakObjectPtr<UMaterialParameterCollection> LastMaterialParameterCollection;
	float LastMPCWetness = -1.f;
	float LastMPCWindIntensity = -1.f;
	FLinearColor LastMPCSunLightVector = FLinearColor(-1.f, -1.f, -1.f, -1.f);
	FLinearColor LastMPCSunLightColor = FLinearColor(-1.f, -1.f, -1.f, -1.f);
	float LastMPCSunLightIntensity = -1.f;

protected:

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<USceneComponent> DefaultComponent;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<USkyLightComponent> SkyLight;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<UDirectionalLightComponent> SunLight;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<UExponentialHeightFogComponent> ExponentialHeightFog;

	UPROPERTY(Transient, BlueprintReadOnly)
		TObjectPtr<USkyAtmosphereComponent> SkyAtmosphere;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<UVolumetricCloudComponent> VolumetricCloud;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<UPostProcessComponent> AtmospherePostProcess;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Atmosphere")
		TObjectPtr<UMaterialInterface> VolumetricCloudMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weather|Effects")
		TSoftObjectPtr<UNiagaraSystem> RainNiagaraSystem;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<UMaterialParameterCollection> MaterialParameterCollection;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName SunLightColorParameterName = FName(TEXT("SunLightColor"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName SunLightIntensityParameterName = FName(TEXT("SunLightIntensity"));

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
		TMap<FString, FNormalWeatherTypeData> Weathers;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TMap<FString, FSpecialWeatherTypeData> SpecialWeathers;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> VolumetricCloudMaterialDynamic;

private:
	UFUNCTION()
	void OnRep_Forecast();
	void EnsureUE5Atmosphere();

	void RefreshWeather(double ServerTime);
	void UpdateAtmosphere(float Time, FTimecode CurrentStartTime, FTimecode NextStartTime, const FString& FallbackWeatherType = FString());
	void AdvanceDayCycle();
	void ApplyOverride(FTimecode Start, const TArray<FWeatherForecastKey>& Middle, FTimecode End, bool bKeepSun);

protected:
	// Also called by the WeatherActorBP construction script.
	UFUNCTION(BlueprintCallable)
	void Update(float Time, FWeatherTimeOfDayData WeatherData, FWeatherTimeOfDayData NextWeatherData);

public:
	FString GetCurrentWeatherType() const { return Forecast.Keys.IsValidIndex(CurrentIndex) ? Forecast.Keys[CurrentIndex].Type : FString(); }
	FString GetNextWeatherType() const { return CurrentIndex != INDEX_NONE && Forecast.Keys.IsValidIndex(CurrentIndex + 1) ? Forecast.Keys[CurrentIndex + 1].Type : FString(); }
	float GetWeatherLerpValue() const { return WeatherLerpValue; }
	int32 GetCurrentTime() const { return static_cast<int32>(CurrentTime); }
	bool IsWeatherReady() const { return CurrentIndex != INDEX_NONE; }

	float GetFogMaxOpacity();
	void SetFogMaxOpacity(float Opacity);
	TArray<FString> GetNormalWeatherTypes();
	TArray<FString> GetSpecialWeathersTypes();
	void SetAllowedWeathers(const TArray<FString>& TheAllowedWeathers);

	bool StartDayCycle(int32 DayLengthMinutes);
	void AddTime(FTimecode Time, int32 SecondsForChange);
	void SetTimeOfDay(FTimecode FinalTime, int32 SecondsForChange, bool bForceNextDay);
	void OverrideWeatherNormal(const TArray<FString>& Types, FTimecode StartTime, const TArray<FTimecode>& Times, FTimecode EndTime, bool bKeepSun);
	void OverrideWeatherSpecial(FString WeatherType, FTimecode StartTime, FTimecode StartFullTime, FTimecode EndFullTime, FTimecode EndTime);
	void AttachRainToCamera(APlayerCameraManager* CameraManager);
};
