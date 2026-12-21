#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeatherTypes.h"
#include "WeatherActor.generated.h"

class APlayerCameraManager;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMeshComponent;
class USkyLightComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class USkyAtmosphereComponent;
class UVolumetricCloudComponent;
class UPostProcessComponent;
class USceneCaptureComponent2D;
class UParticleSystemComponent;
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
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> SkyMaterialDynamic;

	UPROPERTY(ReplicatedUsing = OnRep_Forecast)
	FWeatherForecast Forecast;

	// Derived when a forecast arrives. Indexing never removes keys from replicated state.
	TArray<int32> KeySeconds;
	int32 CurrentIndex = INDEX_NONE;
	double CurrentTime = 0.0;
	float WeatherLerpValue = 0.f;
	bool bAdjustDaylight = false;
	TArray<FString> AllowedWeathers;
	FTimerHandle DayCycleTimer;
	int32 QuarterDayDuration = 0;
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> RainNiagaraComponent;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraSystem> RainNiagaraSystem;

	FName RainSpawnRateParameterName = FName(TEXT("RainSpawnRate"));

	UPROPERTY()
	TWeakObjectPtr<APlayerCameraManager> AttachedCamera;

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

	UPROPERTY(Transient, BlueprintReadOnly)
		TObjectPtr<USkyAtmosphereComponent> SkyAtmosphere;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		UVolumetricCloudComponent* VolumetricCloud;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		UPostProcessComponent* AtmospherePostProcess;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		UParticleSystemComponent* RainParticleSystem;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		USceneCaptureComponent2D* RainDepthCaptureComponent2D;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		UMaterialInterface* SkyMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Atmosphere")
		UMaterialInterface* VolumetricCloudMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Atmosphere")
		bool bUseLegacySkyMesh = false;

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

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> VolumetricCloudMaterialDynamic;

private:
	UFUNCTION()
	void OnRep_Forecast();
	void EnsureUE5Atmosphere();

	void RefreshWeather(double ServerTime);
	void AdvanceDayCycle();
	void AdjustDaylight(FWeatherTimeOfDayData& Weather) const;
	void ApplyOverride(FTimecode Start, const TArray<FWeatherForecastKey>& Middle, FTimecode End, bool bKeepSun);
	static FWeatherTimeOfDayData LerpWeatherF(const FWeatherTimeOfDayData& Before, const FWeatherTimeOfDayData& After, float Time);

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
