#include "WeatherActor.h"
#include "StalkerMP/DevTools/ZatonBenchmark.h"
#include "WeatherTimeline.h"
#include "StalkerMP/StalkerMP.h"

#include "StalkerMP/Levels/WorldAmbientEffectManager.h"
#include "StalkerMP/SMPFunctions.h"
#include "StalkerMP/StalkerMPGameInstance.h"

#include "Components/SkyLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/PostProcessComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "GameFramework/GameStateBase.h"
#include "TimerManager.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Kismet/KismetMathLibrary.h"
#include "UObject/ConstructorHelpers.h"
#include "Misc/Parse.h"
#include "Net/UnrealNetwork.h"




const FString AWeatherActor::ALLOWED_WEATHERS_SETTING_KEY = "Weathers";
const FString AWeatherActor::DEFAULT_ALLOWED_WEATHERS = "clear,partly,cloudy,light_fog,heavy_fog,drizzle,rainy,thunder";

namespace
{
	struct FWeatherModifierProfile
	{
		float CloudCoverage = 0.12f;
		float CloudDensity = 0.20f;
		float CloudDarkness = 0.0f;
		float SunTransmittance = 1.0f;
		float ShadowAmount = 1.0f;
		float FogDensity = 0.0012f;
		float FogHeightFalloff = 0.55f;
		FLinearColor FogTint = FLinearColor(0.70f, 0.78f, 0.88f, 1.0f);
		float RainSpawnRate = 0.0f;
		float RainIntensity = 0.0f;
		FVector RainVelocity = FVector(0.0f, 0.0f, -2200.0f);
		FLinearColor RainColor = FLinearColor(0.55f, 0.60f, 0.66f, 1.0f);
		float WindIntensity = 6.0f;
		float Wetness = 0.0f;
		float BlowoutWeight = 0.0f;
	};

	struct FTimeOfDayAtmosphere
	{
		FQuat LightRotation = FQuat::Identity;
		FLinearColor LightColor = FLinearColor::White;
		float DirectLightIntensity = 8.0f;
		float SkyLightIntensity = 1.0f;
		FLinearColor BaseFogColor = FLinearColor(0.55f, 0.65f, 0.78f, 1.0f);
		float DayFactor = 1.0f;
		float SunElevationDeg = 45.0f;
	};

	FWeatherModifierProfile GetWeatherModifierProfile(const FString& WeatherType)
	{
		FWeatherModifierProfile P;
		if (WeatherType == TEXT("clear") || WeatherType.IsEmpty())
		{
			P.CloudCoverage = 0.12f;
			P.CloudDensity = 0.20f;
			P.CloudDarkness = 0.0f;
			P.SunTransmittance = 1.0f;
			P.ShadowAmount = 1.0f;
			P.FogDensity = 0.0012f;
			P.FogHeightFalloff = 0.55f;
			P.FogTint = FLinearColor(0.72f, 0.80f, 0.90f, 1.0f);
			P.WindIntensity = 6.0f;
			P.Wetness = 0.0f;
		}
		else if (WeatherType == TEXT("partly"))
		{
			P.CloudCoverage = 0.38f;
			P.CloudDensity = 0.45f;
			P.CloudDarkness = 0.15f;
			P.SunTransmittance = 0.85f;
			P.ShadowAmount = 0.75f;
			P.FogDensity = 0.0022f;
			P.FogHeightFalloff = 0.50f;
			P.FogTint = FLinearColor(0.68f, 0.74f, 0.82f, 1.0f);
			P.WindIntensity = 10.0f;
			P.Wetness = 0.0f;
		}
		else if (WeatherType == TEXT("cloudy"))
		{
			P.CloudCoverage = 0.72f;
			P.CloudDensity = 0.68f;
			P.CloudDarkness = 0.40f;
			P.SunTransmittance = 0.58f;
			P.ShadowAmount = 0.20f;
			P.FogDensity = 0.0045f;
			P.FogHeightFalloff = 0.42f;
			P.FogTint = FLinearColor(0.58f, 0.62f, 0.68f, 1.0f);
			P.WindIntensity = 14.0f;
			P.Wetness = 0.10f;
		}
		else if (WeatherType == TEXT("light_fog"))
		{
			P.CloudCoverage = 0.62f;
			P.CloudDensity = 0.55f;
			P.CloudDarkness = 0.32f;
			P.SunTransmittance = 0.52f;
			P.ShadowAmount = 0.25f;
			P.FogDensity = 0.0095f;
			P.FogHeightFalloff = 0.30f;
			P.FogTint = FLinearColor(0.64f, 0.68f, 0.70f, 1.0f);
			P.WindIntensity = 6.0f;
			P.Wetness = 0.25f;
		}
		else if (WeatherType == TEXT("heavy_fog"))
		{
			P.CloudCoverage = 0.82f;
			P.CloudDensity = 0.75f;
			P.CloudDarkness = 0.48f;
			P.SunTransmittance = 0.38f;
			P.ShadowAmount = 0.08f;
			P.FogDensity = 0.0220f;
			P.FogHeightFalloff = 0.20f;
			P.FogTint = FLinearColor(0.60f, 0.64f, 0.65f, 1.0f);
			P.WindIntensity = 4.0f;
			P.Wetness = 0.45f;
		}
		else if (WeatherType == TEXT("drizzle"))
		{
			P.CloudCoverage = 0.82f;
			P.CloudDensity = 0.76f;
			P.CloudDarkness = 0.55f;
			P.SunTransmittance = 0.45f;
			P.ShadowAmount = 0.12f;
			P.FogDensity = 0.0065f;
			P.FogHeightFalloff = 0.36f;
			P.FogTint = FLinearColor(0.52f, 0.56f, 0.60f, 1.0f);
			P.RainSpawnRate = 350.0f;
			P.RainIntensity = 350.0f;
			P.RainVelocity = FVector(40.0f, 25.0f, -1700.0f);
			P.RainColor = FLinearColor(0.60f, 0.63f, 0.66f, 1.0f);
			P.WindIntensity = 16.0f;
			P.Wetness = 0.55f;
		}
		else if (WeatherType == TEXT("rainy"))
		{
			P.CloudCoverage = 0.90f;
			P.CloudDensity = 0.86f;
			P.CloudDarkness = 0.68f;
			P.SunTransmittance = 0.34f;
			P.ShadowAmount = 0.08f;
			P.FogDensity = 0.0085f;
			P.FogHeightFalloff = 0.32f;
			P.FogTint = FLinearColor(0.44f, 0.48f, 0.53f, 1.0f);
			P.RainSpawnRate = 1200.0f;
			P.RainIntensity = 1200.0f;
			P.RainVelocity = FVector(110.0f, 60.0f, -2500.0f);
			P.RainColor = FLinearColor(0.50f, 0.54f, 0.59f, 1.0f);
			P.WindIntensity = 24.0f;
			P.Wetness = 0.85f;
		}
		else if (WeatherType == TEXT("thunder"))
		{
			P.CloudCoverage = 0.98f;
			P.CloudDensity = 0.95f;
			P.CloudDarkness = 0.82f;
			P.SunTransmittance = 0.24f;
			P.ShadowAmount = 0.05f;
			P.FogDensity = 0.0105f;
			P.FogHeightFalloff = 0.28f;
			P.FogTint = FLinearColor(0.36f, 0.40f, 0.46f, 1.0f);
			P.RainSpawnRate = 2800.0f;
			P.RainIntensity = 2800.0f;
			P.RainVelocity = FVector(260.0f, 140.0f, -3400.0f);
			P.RainColor = FLinearColor(0.45f, 0.50f, 0.56f, 1.0f);
			P.WindIntensity = 38.0f;
			P.Wetness = 1.0f;
		}
		else if (WeatherType.StartsWith(TEXT("blowout")))
		{
			P.CloudCoverage = 0.95f;
			P.CloudDensity = 0.92f;
			P.CloudDarkness = 0.78f;
			P.SunTransmittance = 0.32f;
			P.ShadowAmount = 0.12f;
			P.FogDensity = 0.0120f;
			P.FogHeightFalloff = 0.26f;
			P.FogTint = FLinearColor(0.82f, 0.22f, 0.07f, 1.0f);
			P.RainSpawnRate = 0.0f;
			P.RainIntensity = 0.0f;
			P.RainVelocity = FVector(300.0f, 180.0f, -2500.0f);
			P.WindIntensity = 45.0f;
			P.Wetness = 0.15f;
			P.BlowoutWeight = 1.0f;
		}
		return P;
	}

	FWeatherModifierProfile LerpModifierProfile(const FWeatherModifierProfile& A, const FWeatherModifierProfile& B, float Alpha)
	{
		FWeatherModifierProfile Out;
		Out.CloudCoverage = FMath::Lerp(A.CloudCoverage, B.CloudCoverage, Alpha);
		Out.CloudDensity = FMath::Lerp(A.CloudDensity, B.CloudDensity, Alpha);
		Out.CloudDarkness = FMath::Lerp(A.CloudDarkness, B.CloudDarkness, Alpha);
		Out.SunTransmittance = FMath::Lerp(A.SunTransmittance, B.SunTransmittance, Alpha);
		Out.ShadowAmount = FMath::Lerp(A.ShadowAmount, B.ShadowAmount, Alpha);
		Out.FogDensity = FMath::Lerp(A.FogDensity, B.FogDensity, Alpha);
		Out.FogHeightFalloff = FMath::Lerp(A.FogHeightFalloff, B.FogHeightFalloff, Alpha);
		Out.FogTint = FMath::Lerp(A.FogTint, B.FogTint, Alpha);
		Out.RainSpawnRate = FMath::Lerp(A.RainSpawnRate, B.RainSpawnRate, Alpha);
		Out.RainIntensity = FMath::Lerp(A.RainIntensity, B.RainIntensity, Alpha);
		Out.RainVelocity = FMath::Lerp(A.RainVelocity, B.RainVelocity, Alpha);
		Out.RainColor = FMath::Lerp(A.RainColor, B.RainColor, Alpha);
		Out.WindIntensity = FMath::Lerp(A.WindIntensity, B.WindIntensity, Alpha);
		Out.Wetness = FMath::Lerp(A.Wetness, B.Wetness, Alpha);
		Out.BlowoutWeight = FMath::Lerp(A.BlowoutWeight, B.BlowoutWeight, Alpha);
		return Out;
	}

	// Unified physical time-of-day astronomy for the Zone (~51 deg N):
	// sunrise ~05:30, solar noon ~13:00 (58 deg elevation), sunset ~20:30.
	FTimeOfDayAtmosphere EvaluateTimeOfDay(float TimeSeconds)
	{
		FTimeOfDayAtmosphere Out;
		const float WrappedSeconds = FMath::Fmod(FMath::Fmod(TimeSeconds, 86400.0f) + 86400.0f, 86400.0f);
		const float Hours = WrappedSeconds / 3600.0f;

		// Solar phase: 0 at 05:30 sunrise, PI/2 at 13:00 noon, PI at 20:30 sunset.
		const float SunAngleRad = ((Hours - 13.0f) / 12.0f) * PI;
		// Elevation peaks at +58 deg at 13:00, crosses 0 deg around 05:30 and 20:30, dips to -28 deg at 01:00.
		const float SunElevationDeg = 15.0f + 43.0f * FMath::Cos(SunAngleRad);
		const float SunAzimuthDeg = -90.0f + ((Hours - 6.0f) / 24.0f) * 360.0f;

		const float DayFactor = FMath::SmoothStep(-3.0f, 10.0f, SunElevationDeg);
		const float HighSunFactor = FMath::SmoothStep(4.0f, 24.0f, SunElevationDeg);
		Out.DayFactor = DayFactor;
		Out.SunElevationDeg = SunElevationDeg;

		if (SunElevationDeg > -1.0f)
		{
			// DirectionalLight forward vector points toward the ground when Pitch is negative.
			const float ClampedPitch = -FMath::Clamp(SunElevationDeg, 2.0f, 80.0f);
			Out.LightRotation = FRotator(ClampedPitch, SunAzimuthDeg, 0.0f).Quaternion();

			const FLinearColor HorizonColor(1.0f, 0.56f, 0.28f, 1.0f);
			const FLinearColor NoonColor(1.0f, 0.96f, 0.90f, 1.0f);
			Out.LightColor = FMath::Lerp(HorizonColor, NoonColor, HighSunFactor);
			Out.DirectLightIntensity = FMath::Lerp(1.6f, 8.5f, HighSunFactor) * FMath::SmoothStep(-1.0f, 4.0f, SunElevationDeg);
		}
		else
		{
			// Moonlight from opposite side of the sky during night, ramped smoothly below the horizon.
			const float MoonElevationDeg = FMath::Clamp(24.0f + 12.0f * FMath::Cos(SunAngleRad + PI), 14.0f, 38.0f);
			const float MoonAzimuthDeg = SunAzimuthDeg + 180.0f;
			Out.LightRotation = FRotator(-MoonElevationDeg, MoonAzimuthDeg, 0.0f).Quaternion();
			Out.LightColor = FLinearColor(0.46f, 0.58f, 0.80f, 1.0f);
			Out.DirectLightIntensity = 0.30f * FMath::SmoothStep(-1.0f, -6.0f, SunElevationDeg);
		}

		Out.SkyLightIntensity = FMath::Lerp(0.75f, 1.0f, DayFactor);

		const FLinearColor NightFog(0.03f, 0.045f, 0.075f, 1.0f);
		const FLinearColor TwilightFog(0.32f, 0.25f, 0.22f, 1.0f);
		const FLinearColor DayFog(0.45f, 0.52f, 0.60f, 1.0f);
		const float TwilightWeight = FMath::Clamp(1.0f - FMath::Abs(SunElevationDeg - 3.0f) / 11.0f, 0.0f, 1.0f);
		Out.BaseFogColor = FMath::Lerp(FMath::Lerp(NightFog, DayFog, DayFactor), TwilightFog, TwilightWeight * 0.65f);

		return Out;
	}

	void ApplyLogicalTransitionGraph(TMap<FString, FNormalWeatherTypeData>& Weathers)
	{
		auto SetTransitions = [&Weathers](const TCHAR* FromType, std::initializer_list<TPair<const TCHAR*, int32>> Edges)
		{
			FNormalWeatherTypeData* Data = Weathers.Find(FromType);
			if (!Data)
			{
				return;
			}
			Data->NextPossibleWeathers.Reset();
			for (const TPair<const TCHAR*, int32>& Edge : Edges)
			{
				FNextPossibleWeather& Entry = Data->NextPossibleWeathers.AddDefaulted_GetRef();
				Entry.WeatherType = Edge.Key;
				Entry.Possibility = Edge.Value;
			}
		};

		// Strictly logical Markov transitions: no instant jumps from clear to rain/heavy_fog.
		SetTransitions(TEXT("clear"),     { {TEXT("clear"), 75}, {TEXT("partly"), 25} });
		SetTransitions(TEXT("partly"),    { {TEXT("partly"), 60}, {TEXT("clear"), 20}, {TEXT("cloudy"), 15}, {TEXT("light_fog"), 5} });
		SetTransitions(TEXT("cloudy"),    { {TEXT("cloudy"), 50}, {TEXT("partly"), 18}, {TEXT("drizzle"), 17}, {TEXT("light_fog"), 15} });
		SetTransitions(TEXT("light_fog"), { {TEXT("light_fog"), 50}, {TEXT("cloudy"), 20}, {TEXT("heavy_fog"), 15}, {TEXT("drizzle"), 10}, {TEXT("partly"), 5} });
		SetTransitions(TEXT("heavy_fog"), { {TEXT("heavy_fog"), 55}, {TEXT("light_fog"), 35}, {TEXT("cloudy"), 10} });
		SetTransitions(TEXT("drizzle"),   { {TEXT("drizzle"), 50}, {TEXT("cloudy"), 20}, {TEXT("rainy"), 20}, {TEXT("light_fog"), 10} });
		SetTransitions(TEXT("rainy"),     { {TEXT("rainy"), 55}, {TEXT("drizzle"), 25}, {TEXT("thunder"), 15}, {TEXT("cloudy"), 5} });
		SetTransitions(TEXT("thunder"),   { {TEXT("thunder"), 45}, {TEXT("rainy"), 40}, {TEXT("drizzle"), 15} });
	}

	bool GetCloudScalarDefault(UMaterialInterface* Material, const FName ParameterName, float& OutValue)
	{
		return Material && !ParameterName.IsNone()
			&& Material->GetScalarParameterDefaultValue(FMaterialParameterInfo(ParameterName), OutValue);
	}

	bool GetCloudVectorDefault(UMaterialInterface* Material, const FName ParameterName, FLinearColor& OutValue)
	{
		return Material && !ParameterName.IsNone()
			&& Material->GetVectorParameterDefaultValue(FMaterialParameterInfo(ParameterName), OutValue);
	}
}


AWeatherActor::AWeatherActor()
{
	PrimaryActorTick.bAllowTickOnDedicatedServer = true;
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

	DefaultComponent = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultComponent"));
	DefaultComponent->SetMobility(EComponentMobility::Static);
	RootComponent = DefaultComponent;

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->SourceType = ESkyLightSourceType::SLS_CapturedScene;
	SkyLight->CastShadows = true;
	SkyLight->bRealTimeCapture = true;
	SkyLight->SetupAttachment(RootComponent);

	SunLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("SunLight"));
	SunLight->SetMobility(EComponentMobility::Movable);
	SunLight->bEnableLightShaftBloom = true;
	SunLight->bEnableLightShaftOcclusion = true;
	SunLight->Intensity = 2.0;
	SunLight->BloomScale = 0.025f;
	SunLight->BloomMaxBrightness = 10;
	SunLight->bUseRayTracedDistanceFieldShadows = true;
	SunLight->DistanceFieldShadowDistance = 200000;
	SunLight->SetAtmosphereSunLight(true);
	SunLight->SetAtmosphereSunLightIndex(0);
	SunLight->bCastCloudShadows = true;
	SunLight->CloudShadowStrength = 1.0f;
	SunLight->CloudShadowOnAtmosphereStrength = 1.0f;
	SunLight->CloudShadowOnSurfaceStrength = 1.0f;
	SunLight->CloudShadowExtent = 150.0f;
	SunLight->CloudShadowMapResolutionScale = 1.0f;
	SunLight->SetupAttachment(RootComponent);

	VolumetricCloud = CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("VolumetricCloud"));
	VolumetricCloud->SetMobility(EComponentMobility::Movable);
	VolumetricCloud->LayerBottomAltitude = 2.0f;
	VolumetricCloud->LayerHeight = 4.0f;
	VolumetricCloud->TracingMaxDistance = 50.0f;
	VolumetricCloud->ViewSampleCountScale = 0.85f;
	VolumetricCloud->ReflectionViewSampleCountScaleValue = 0.5f;
	VolumetricCloud->ShadowViewSampleCountScale = 0.75f;
	VolumetricCloud->ShadowReflectionViewSampleCountScaleValue = 0.5f;
	VolumetricCloud->StopTracingTransmittanceThreshold = 0.005f;
	VolumetricCloud->bUsePerSampleAtmosphericLightTransmittance = true;
	VolumetricCloud->SetupAttachment(RootComponent);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> CloudMaterialFinder(
		TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst"));
	if (CloudMaterialFinder.Succeeded())
	{
		VolumetricCloudMaterial = CloudMaterialFinder.Object;
		VolumetricCloud->SetMaterial(VolumetricCloudMaterial);
	}

	AtmospherePostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("AtmospherePostProcess"));
	AtmospherePostProcess->SetMobility(EComponentMobility::Movable);
	AtmospherePostProcess->bUnbound = true;
	AtmospherePostProcess->BlendWeight = 1.0f;
	AtmospherePostProcess->Settings.bOverride_AutoExposureMethod = true;
	AtmospherePostProcess->Settings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
	AtmospherePostProcess->Settings.bOverride_AutoExposureMinBrightness = true;
	AtmospherePostProcess->Settings.AutoExposureMinBrightness = -2.0f;
	AtmospherePostProcess->Settings.bOverride_AutoExposureMaxBrightness = true;
	AtmospherePostProcess->Settings.AutoExposureMaxBrightness = 3.0f;
	AtmospherePostProcess->Settings.bOverride_AutoExposureBias = true;
	AtmospherePostProcess->Settings.AutoExposureBias = 0.0f;
	AtmospherePostProcess->Settings.bOverride_LumenSkylightLeaking = true;
	AtmospherePostProcess->Settings.LumenSkylightLeaking = 0.08f;
	AtmospherePostProcess->Settings.bOverride_LumenFullSkylightLeakingDistance = true;
	AtmospherePostProcess->Settings.LumenFullSkylightLeakingDistance = 600.0f;
	AtmospherePostProcess->Settings.bOverride_LumenDiffuseColorBoost = true;
	AtmospherePostProcess->Settings.LumenDiffuseColorBoost = 1.25f;
	AtmospherePostProcess->Settings.bOverride_BloomIntensity = true;
	AtmospherePostProcess->Settings.BloomIntensity = 0.35f;
	AtmospherePostProcess->Settings.bOverride_ColorSaturation = true;
	AtmospherePostProcess->Settings.ColorSaturation = FVector4(0.9f, 0.9f, 0.9f, 1.0f);
	AtmospherePostProcess->bEnabled = true;
	AtmospherePostProcess->SetupAttachment(RootComponent);

	ExponentialHeightFog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("ExponentialHeightFog"));
	ExponentialHeightFog->SetMobility(EComponentMobility::Static);
	ExponentialHeightFog->SetAbsolute(false, false, true);
	ExponentialHeightFog->bEnableVolumetricFog = true;
	ExponentialHeightFog->SetupAttachment(RootComponent);
}

void AWeatherActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AWeatherActor, Forecast);
}

void AWeatherActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	bHasAppliedRenderState = false;
	LastMaterialParameterCollection.Reset();
	EnsureUE5Atmosphere();
}


void AWeatherActor::EnsureUE5Atmosphere()

{
	if (IsTemplate() || !GetWorld())
	{
		return;
	}

	if (GetNetMode() != NM_DedicatedServer)
	{
		if (!IsValid(SkyAtmosphere))
		{
			SkyAtmosphere = FindComponentByClass<USkyAtmosphereComponent>();
			if (!IsValid(SkyAtmosphere))
			{
				SkyAtmosphere = NewObject<USkyAtmosphereComponent>(this, TEXT("SkyAtmosphere"));
				SkyAtmosphere->SetMobility(EComponentMobility::Movable);
				SkyAtmosphere->SetGroundAlbedo(FColor(95, 100, 88));
				SkyAtmosphere->SetupAttachment(RootComponent);
				SkyAtmosphere->RegisterComponent();
			}
		}
		SunLight->SetAtmosphereSunLight(true);
		SunLight->SetAtmosphereSunLightIndex(0);
		SunLight->bCastCloudShadows = true;
		SunLight->CloudShadowStrength = 1.0f;
		SunLight->CloudShadowOnAtmosphereStrength = 1.0f;
		SunLight->CloudShadowOnSurfaceStrength = 1.0f;
		SunLight->CloudShadowExtent = 150.0f;
		SunLight->CloudShadowMapResolutionScale = 1.0f;
		SunLight->MarkRenderStateDirty();

		if (VolumetricCloud)
		{
			VolumetricCloud->LayerBottomAltitude = 2.0f;
			VolumetricCloud->LayerHeight = 4.0f;
			VolumetricCloud->TracingMaxDistance = 50.0f;
			VolumetricCloud->ViewSampleCountScale = 0.85f;
			VolumetricCloud->ReflectionViewSampleCountScaleValue = 0.5f;
			VolumetricCloud->ShadowViewSampleCountScale = 0.75f;
			VolumetricCloud->ShadowReflectionViewSampleCountScaleValue = 0.5f;
			VolumetricCloud->StopTracingTransmittanceThreshold = 0.005f;
			VolumetricCloud->bUsePerSampleAtmosphericLightTransmittance = true;
			VolumetricCloud->MarkRenderStateDirty();
		}
	}

	SkyLight->SetRealTimeCapture(true);
	SkyLight->SetCastShadows(true);
	SkyLight->MinOcclusion = 0.2f;
	SkyLight->bLowerHemisphereIsBlack = false;
	SkyLight->LowerHemisphereColor = FLinearColor(0.08f, 0.09f, 0.08f, 1.0f);
	SkyLight->MarkRenderStateDirty();
}

void AWeatherActor::BeginPlay()
{
	Super::BeginPlay();
	bHasAppliedRenderState = false;
	LastMaterialParameterCollection.Reset();
	EnsureUE5Atmosphere();
	if (GetNetMode() != NM_DedicatedServer && !RainNiagaraComponent)
	{
		RainNiagaraComponent = NewObject<UNiagaraComponent>(this, TEXT("RainNiagaraComponent"));
		RainNiagaraComponent->SetMobility(EComponentMobility::Movable);
		RainNiagaraComponent->SetAbsolute(false, false, true);
		RainNiagaraComponent->SetAutoActivate(false);
		RainNiagaraComponent->SetupAttachment(RootComponent);
		RainNiagaraComponent->RegisterComponent();
		RainNiagaraSystem = Cast<UNiagaraSystem>(StaticLoadObject(UNiagaraSystem::StaticClass(), nullptr,
			TEXT("/Game/Levels/Weather/NS_StalkerRain.NS_StalkerRain"), nullptr, LOAD_Quiet));
		if (RainNiagaraSystem)
		{
			RainNiagaraComponent->SetAsset(RainNiagaraSystem);
		}
	}

	if (GetNetMode() == NM_DedicatedServer)
	{
		if (RainNiagaraComponent)
		{
			RainNiagaraComponent->Deactivate();
		}
		VolumetricCloud->SetVisibility(false);
		VolumetricCloud->SetHiddenInGame(true);
	}
	else if (GetWorld()->IsGameWorld())
	{
		bAdjustDaylight = UGameplayStatics::GetCurrentLevelName(this, true) == TEXT("Zaton");
		AtmospherePostProcess->bEnabled = true;
		VolumetricCloud->SetVisibility(true);
		VolumetricCloud->SetHiddenInGame(false);
		if (VolumetricCloudMaterial)
		{
			VolumetricCloudMaterialDynamic = UMaterialInstanceDynamic::Create(VolumetricCloudMaterial, this);
			VolumetricCloud->SetMaterial(VolumetricCloudMaterialDynamic);
		}
	}

	if (HasAuthority())
	{
		ApplyLogicalTransitionGraph(Weathers);

		UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
		const FString Config = Settings ? Settings->GetStringSettingValue(ESettingsType::Server,
			ALLOWED_WEATHERS_SETTING_KEY, DEFAULT_ALLOWED_WEATHERS) : DEFAULT_ALLOWED_WEATHERS;
		TArray<FString> ConfiguredWeathers;
		Config.ParseIntoArray(ConfiguredWeathers, TEXT(","), true);
		const bool bBenchmark = ZatonBenchmark::IsEnabled(GetWorld());
		if (bBenchmark)
		{
			FString BenchmarkWeather;
			if (FParse::Value(FCommandLine::Get(), TEXT("BenchmarkWeather="), BenchmarkWeather))
			{
				BenchmarkWeather.TrimStartAndEndInline();
				BenchmarkWeather.ToLowerInline();
			}
			ConfiguredWeathers = (!BenchmarkWeather.IsEmpty() && Weathers.Contains(BenchmarkWeather))
				? TArray<FString>{ BenchmarkWeather } : TArray<FString>{ TEXT("clear") };
			if (!BenchmarkWeather.IsEmpty() && Weathers.Contains(BenchmarkWeather))
			{
				UE_LOG(LogStalkerWeather, Display, TEXT("Zaton benchmark weather override: %s"), *BenchmarkWeather);
			}
		}
		SetAllowedWeathers(ConfiguredWeathers);
		if (AllowedWeathers.IsEmpty())
		{
			UE_LOG(LogStalkerWeather, Error, TEXT("%s has no usable weather data"), *GetName());
			return;
		}

		const int32 Hour = UKismetMathLibrary::RandomInteger(24);
		const int32 Minute = UKismetMathLibrary::RandomInteger(60);
		SetTimeOfDay(FTimecode(bBenchmark ? 12 : Hour, bBenchmark ? 0 : Minute, 0, 0, false), 0, false);
	}

	if (AWorldAmbientEffectManager* Manager = GetWorld()->SpawnActor<AWorldAmbientEffectManager>())
	{
		Manager->SetWeatherActor(this);
	}
}

void AWeatherActor::SetAllowedWeathers(const TArray<FString> &TheAllowedWeathers)
{
	auto IsUnavailable = [this](const FString& Type)
	{
		const FNormalWeatherTypeData* Data = Weathers.Find(Type);
		return !Data || !WeatherTimeline::IsUsable(*Data);
	};

	AllowedWeathers = TheAllowedWeathers;
	for (FString& Type : AllowedWeathers)
	{
		Type.TrimStartAndEndInline();
	}
	if (AllowedWeathers.RemoveAll(IsUnavailable) > 0)
	{
		UE_LOG(LogStalkerWeather, Warning, TEXT("%s ignored unavailable weather types in '%s'"),
			*GetName(), *FString::Join(TheAllowedWeathers, TEXT(",")));
	}
	if (AllowedWeathers.Num() == 0)
	{
		DEFAULT_ALLOWED_WEATHERS.ParseIntoArray(AllowedWeathers, TEXT(","), true);
		AllowedWeathers.RemoveAll(IsUnavailable);
	}
	if (AllowedWeathers.Num() == 0)
	{
		Weathers.GetKeys(AllowedWeathers);
		AllowedWeathers.RemoveAll(IsUnavailable);
	}
}

void AWeatherActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (const AGameStateBase* State = GetWorld()->GetGameState())
	{
		RefreshWeather(State->GetServerWorldTimeSeconds());
	}
	if (APlayerCameraManager* Camera = AttachedCamera.Get())
	{
		if (RainNiagaraComponent)
		{
			// Spawn rain volume above the camera with mild velocity lead so drops fall naturally around the player.
			const FVector RainLocation = Camera->GetCameraLocation()
				+ FVector(0.0f, 0.0f, 850.0f)
				+ Camera->GetVelocity() * 0.35f;
			RainNiagaraComponent->SetWorldLocation(RainLocation);
		}
	}
}

void AWeatherActor::OnRep_Forecast()
{
	CurrentIndex = INDEX_NONE;
	if (!WeatherTimeline::GetKeySeconds(Forecast, KeySeconds))
	{
		KeySeconds.Reset();
		UE_LOG(LogStalkerWeather, Error, TEXT("%s invalid weather forecast"), *GetName());
		return;
	}

	UE_LOG(LogStalkerWeather, Log, TEXT("%s forecast seed=%d clock=%d->%d duration=%ds keys=%d weather=%s->%s"),
		*GetName(), Forecast.Seed, Forecast.StartSecond, Forecast.EndSecond % USMPFunctions::SECONDS_IN_DAY,
		Forecast.Duration, Forecast.Keys.Num(), *Forecast.Keys[0].Type, *Forecast.Keys[1].Type);
	// A client may receive the forecast before BeginPlay or the GameState. Tick also
	// samples this same snapshot once the server clock is available.
	if (HasAuthority())
	{
		RefreshWeather(GetWorld()->GetTimeSeconds());
		ForceNetUpdate();
	}
}

void AWeatherActor::RefreshWeather(double ServerTime)
{
	if (KeySeconds.IsEmpty())
	{
		return;
	}
	const double Second = WeatherTimeline::TimeAt(Forecast, ServerTime);
	const int32 Index = WeatherTimeline::FindInterval(KeySeconds, Second);
	if (Index == INDEX_NONE)
	{
		return;
	}
	if (CurrentIndex != Index)
	{
		UE_LOG(LogStalkerWeather, Log, TEXT("%s interval seed=%d key=%d seconds=%d->%d"),
			*GetName(), Forecast.Seed, Index, KeySeconds[Index], KeySeconds[Index + 1]);
	}
	CurrentIndex = Index;
	CurrentTime = FMath::Fmod(Second, static_cast<double>(USMPFunctions::SECONDS_IN_DAY));
	const FWeatherTimeOfDayData& Current = Forecast.Keys[Index].Data;
	const FWeatherTimeOfDayData& Next = Forecast.Keys[Index + 1].Data;
	if (GetNetMode() == NM_DedicatedServer)
	{
		WeatherLerpValue = WeatherTimeline::Blend(Current.StartTime, Next.StartTime, static_cast<float>(CurrentTime));
	}
	else
	{
		Update(static_cast<float>(CurrentTime), Current, Next);
	}
}

void AWeatherActor::AdjustDaylight(FWeatherTimeOfDayData& Weather) const
{
	// The directional light also supplies moonlight. Fade the adjustment with the sky, fog and blowouts.
	const FString CurrentWeatherType = GetCurrentWeatherType();
	const FString NextWeatherType = GetNextWeatherType();
	const FLinearColor& Sky = Weather.SkyLightColor;
	const float Luminance = Sky.R * 0.2126f + Sky.G * 0.7152f + Sky.B * 0.0722f;
	const float Blend = FMath::Clamp(WeatherLerpValue, 0.f, 1.f);
	const float NormalWeather = FMath::Lerp(CurrentWeatherType.StartsWith(TEXT("blowout")) ? 0.f : 1.f,
		NextWeatherType.StartsWith(TEXT("blowout")) ? 0.f : 1.f, Blend);
	const float Daylight = NormalWeather * FMath::SmoothStep(0.021f, 0.046f, Luminance)
		* (1.f - FMath::SmoothStep(0.05f, 0.15f, Weather.FogDensity));
	if (Daylight == 0.f)
	{
		return;
	}

	const auto ClearSkyWeight = [](const FString& Type)
	{
		return Type == TEXT("clear") ? 1.f : (Type == TEXT("partly") ? 0.25f : 0.f);
	};
	const float Clear = FMath::Lerp(ClearSkyWeight(CurrentWeatherType), ClearSkyWeight(NextWeatherType), Blend);
	const float LowSun = 1.f - FMath::SmoothStep(0.047f, 0.066f, Luminance);

	// Strengthen direct sunlight at noon and bring out shaded surfaces towards evening.
	Weather.SunLightIntensity *= 1.f + Daylight * (0.25f + 0.20f * Clear);
	Weather.SkyLightIntensity *= 1.f + Daylight * (0.14f + Clear * (0.06f + 0.24f * LowSun));
	const float SkyScale = 1.f - 0.10f * Daylight * Clear;
	Weather.SkyColor.R *= SkyScale;
	Weather.SkyColor.G *= SkyScale;
	Weather.SkyColor.B *= SkyScale;
}

void AWeatherActor::Update(float Time, FWeatherTimeOfDayData WeatherData, FWeatherTimeOfDayData NextWeatherData)
{
	WeatherLerpValue = WeatherTimeline::Blend(WeatherData.StartTime, NextWeatherData.StartTime, Time);
	const float WeatherBlend = FMath::Clamp(WeatherLerpValue, 0.0f, 1.0f);

	FString CurrentWeatherType = GetCurrentWeatherType();
	FString NextWeatherType = GetNextWeatherType();
	if (CurrentWeatherType.IsEmpty())
	{
		CurrentWeatherType = WeatherData.RainIntensity > 0 ? TEXT("rainy") : TEXT("clear");
	}
	if (NextWeatherType.IsEmpty())
	{
		NextWeatherType = CurrentWeatherType;
	}

	const FTimeOfDayAtmosphere TimeOfDay = EvaluateTimeOfDay(Time);
	const FWeatherModifierProfile Modifier = LerpModifierProfile(
		GetWeatherModifierProfile(CurrentWeatherType),
		GetWeatherModifierProfile(NextWeatherType),
		WeatherBlend);

	const float OvercastWeight = FMath::Clamp(Modifier.CloudCoverage, 0.0f, 1.0f);
	const float BlowoutWeight = FMath::Clamp(Modifier.BlowoutWeight, 0.0f, 1.0f);
	const FQuat CurrentSunRotation = TimeOfDay.LightRotation;

	// Combine physical time-of-day light with weather modifiers (overcast cooling, blowout tint).
	const FLinearColor OvercastTint(0.76f, 0.82f, 0.90f, 1.0f);
	const FLinearColor BlowoutLightTint(0.95f, 0.32f, 0.14f, 1.0f);
	FLinearColor SunColor = FMath::Lerp(TimeOfDay.LightColor, OvercastTint, Modifier.CloudDarkness * 0.65f * TimeOfDay.DayFactor);
	SunColor = FMath::Lerp(SunColor, BlowoutLightTint, BlowoutWeight * 0.85f);

	const float BaseIntensity = TimeOfDay.DirectLightIntensity * Modifier.SunTransmittance;
	const float SunIntensity = TimeOfDay.DayFactor > 0.0f
		? FMath::Clamp(BaseIntensity, 0.0f, 10.0f)
		: FMath::Clamp(BaseIntensity, 0.0f, 0.35f);

	// Occlude the sky sun disk and disable sun light-shafts when overcast clouds cover the sky or at night.
	const float SunAboveHorizon = FMath::SmoothStep(0.0f, 5.0f, TimeOfDay.SunElevationDeg);
	const float SunDiskVisibility = SunAboveHorizon * FMath::Clamp(1.0f - FMath::SmoothStep(0.32f, 0.62f, Modifier.CloudCoverage), 0.0f, 1.0f);
	const float TargetShadowAmount = FMath::Lerp(0.45f, Modifier.ShadowAmount, TimeOfDay.DayFactor);

	const bool bForceApply = !bHasAppliedRenderState;
	constexpr float ColorTolerance = 0.002f;
	constexpr float ScalarTolerance = 0.002f;

	if (MaterialParameterCollection)
	{
		const bool bForceApplyMPC = bForceApply || LastMaterialParameterCollection.Get() != MaterialParameterCollection;
		LastMaterialParameterCollection = MaterialParameterCollection;

		if (bForceApplyMPC || !FMath::IsNearlyEqual(LastMPCWetness, Modifier.Wetness, ScalarTolerance))
		{
			UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), MaterialParameterCollection, WetnessParameterName, Modifier.Wetness);
			LastMPCWetness = Modifier.Wetness;
		}
		if (bForceApplyMPC || !FMath::IsNearlyEqual(LastMPCWindIntensity, Modifier.WindIntensity, ScalarTolerance))
		{
			UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), MaterialParameterCollection, WindIntensityParameterName, Modifier.WindIntensity);
			LastMPCWindIntensity = Modifier.WindIntensity;
		}
		const FLinearColor SunLightVectorColor(CurrentSunRotation.Vector());
		if (bForceApplyMPC || !LastMPCSunLightVector.Equals(SunLightVectorColor, 0.0005f))
		{
			UKismetMaterialLibrary::SetVectorParameterValue(GetWorld(), MaterialParameterCollection, SunLightVectorParameterName, SunLightVectorColor);
			LastMPCSunLightVector = SunLightVectorColor;
		}
		if (bForceApplyMPC || !LastMPCSunLightColor.Equals(SunColor, ColorTolerance))
		{
			UKismetMaterialLibrary::SetVectorParameterValue(GetWorld(), MaterialParameterCollection, SunLightColorParameterName, SunColor);
			LastMPCSunLightColor = SunColor;
		}
		if (bForceApplyMPC || !FMath::IsNearlyEqual(LastMPCSunLightIntensity, SunIntensity, ScalarTolerance))
		{
			UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), MaterialParameterCollection, SunLightIntensityParameterName, SunIntensity);
			LastMPCSunLightIntensity = SunIntensity;
		}
	}

	if (bForceApply || !LastSunRotation.Equals(CurrentSunRotation, 0.0005f))
	{
		SunLight->SetWorldRotation(CurrentSunRotation);
		LastSunRotation = CurrentSunRotation;
	}
	if (bForceApply || !FMath::IsNearlyEqual(LastSunIntensity, SunIntensity, ScalarTolerance))
	{
		SunLight->SetIntensity(SunIntensity);
		LastSunIntensity = SunIntensity;
	}
	if (bForceApply || !LastSunColor.Equals(SunColor, ColorTolerance))
	{
		SunLight->SetLightColor(SunColor);
		LastSunColor = SunColor;
	}

	if (bForceApply || !FMath::IsNearlyEqual(LastShadowAmount, TargetShadowAmount, ScalarTolerance))
	{
		SunLight->SetShadowAmount(TargetShadowAmount);
		LastShadowAmount = TargetShadowAmount;
	}

	const float SkyIntensity = FMath::Clamp(
		TimeOfDay.SkyLightIntensity * FMath::Lerp(1.0f, 1.45f, OvercastWeight * TimeOfDay.DayFactor),
		0.70f, 1.55f);
	const FLinearColor TargetSkyColor = FLinearColor::White;
	if (bForceApply || !FMath::IsNearlyEqual(LastSkyIntensity, SkyIntensity, ScalarTolerance))
	{
		SkyLight->SetIntensity(SkyIntensity);
		LastSkyIntensity = SkyIntensity;
	}
	if (bForceApply || !LastSkyColor.Equals(TargetSkyColor, ColorTolerance))
	{
		SkyLight->SetLightColor(TargetSkyColor);
		LastSkyColor = TargetSkyColor;
	}

	const float FogDensity = FMath::Clamp(Modifier.FogDensity, 0.0010f, 0.025f);
	const float FogHeightFalloff = FMath::Clamp(Modifier.FogHeightFalloff, 0.15f, 1.0f);
	const FLinearColor NormalFogColor = TimeOfDay.BaseFogColor * Modifier.FogTint;
	const FLinearColor BlowoutFogColor = FLinearColor(0.82f, 0.22f, 0.07f, 1.0f) * FMath::Lerp(0.35f, 1.0f, TimeOfDay.DayFactor);
	const FLinearColor FogMoodColor = FMath::Lerp(NormalFogColor, BlowoutFogColor, BlowoutWeight);
	if (bForceApply || !FMath::IsNearlyEqual(LastFogDensity, FogDensity, 0.0001f))
	{
		ExponentialHeightFog->SetFogDensity(FogDensity);
		LastFogDensity = FogDensity;
	}
	if (bForceApply || !FMath::IsNearlyEqual(LastFogHeightFalloff, FogHeightFalloff, ScalarTolerance))
	{
		ExponentialHeightFog->SetFogHeightFalloff(FogHeightFalloff);
		LastFogHeightFalloff = FogHeightFalloff;
	}
	if (bForceApply || !LastFogColor.Equals(FogMoodColor, ColorTolerance))
	{
		ExponentialHeightFog->SetFogInscatteringColor(FogMoodColor);
		LastFogColor = FogMoodColor;
	}
	ExponentialHeightFog->bEnableVolumetricFog = true;

	const bool bSunDiskChanged = bForceApply
		|| !FMath::IsNearlyEqual(LastSunDiskVisibility, SunDiskVisibility, ScalarTolerance);
	if (bSunDiskChanged)
	{
		LastSunDiskVisibility = SunDiskVisibility;
		SunLight->SetAtmosphereSunDiskColorScale(FLinearColor::White * SunDiskVisibility);
		const bool bEnableSunShafts = SunDiskVisibility > 0.25f;
		SunLight->SetEnableLightShaftBloom(bEnableSunShafts);
		SunLight->SetEnableLightShaftOcclusion(bEnableSunShafts);
	}

	const bool bAtmosphereChanged = bForceApply
		|| !FMath::IsNearlyEqual(LastOvercastWeight, OvercastWeight, ScalarTolerance)
		|| !FMath::IsNearlyEqual(LastBlowoutWeight, BlowoutWeight, ScalarTolerance);
	if (bAtmosphereChanged)
	{
		LastOvercastWeight = OvercastWeight;
		LastBlowoutWeight = BlowoutWeight;
		SunLight->SetLightSourceAngle(FMath::Lerp(0.5357f, 10.0f, OvercastWeight));
		if (SkyAtmosphere)
		{
			const FLinearColor NaturalRayleigh(0.175287f, 0.409607f, 1.0f, 1.0f);
			const FLinearColor OvercastRayleigh(0.30f, 0.36f, 0.44f, 1.0f);
			const FLinearColor BlowoutRayleigh(1.0f, 0.18f, 0.05f, 1.0f);
			const FLinearColor NaturalMie(1.0f, 1.0f, 1.0f, 1.0f);
			const FLinearColor BlowoutMie(1.0f, 0.25f, 0.08f, 1.0f);
			const FLinearColor WeatherRayleigh = FMath::Lerp(NaturalRayleigh, OvercastRayleigh,
				FMath::Clamp(Modifier.CloudDarkness * 0.70f, 0.0f, 1.0f));
			SkyAtmosphere->SetRayleighScattering(FMath::Lerp(WeatherRayleigh, BlowoutRayleigh, BlowoutWeight));
			SkyAtmosphere->SetRayleighScatteringScale(FMath::Lerp(0.0331f, 0.055f, BlowoutWeight));
			SkyAtmosphere->SetMieScattering(FMath::Lerp(NaturalMie, BlowoutMie, BlowoutWeight));
			SkyAtmosphere->SetMieScatteringScale(FMath::Clamp(0.003996f + OvercastWeight * 0.0030f
				+ BlowoutWeight * 0.0085f, 0.003996f, 0.015f));
			SkyAtmosphere->SetMieAnisotropy(FMath::Lerp(0.80f, 0.32f, OvercastWeight));
		}

		if (VolumetricCloud)
		{
			const bool bDedicatedServer = GetNetMode() == NM_DedicatedServer;
			if (VolumetricCloud->IsVisible() == bDedicatedServer)
			{
				VolumetricCloud->SetVisibility(!bDedicatedServer);
			}
			if (VolumetricCloud->bHiddenInGame != bDedicatedServer)
			{
				VolumetricCloud->SetHiddenInGame(bDedicatedServer);
			}
			if (VolumetricCloudMaterial)
			{
				if (!VolumetricCloudMaterialDynamic)
				{
					VolumetricCloudMaterialDynamic = UMaterialInstanceDynamic::Create(VolumetricCloudMaterial, this);
					VolumetricCloud->SetMaterial(VolumetricCloudMaterialDynamic);
				}

				// Drive Epic's m_SimpleVolumetricCloud_Inst real parameter names:
				// Cloud_GlobalCoverage (-0.32 clear .. +0.90 storm),
				// Cloud_GlobalDensity (0.035 opaque cumulus .. 0.088 thick storm),
				// StormClouds (0..1), Cloud_AlbedoColor, Storm_AlbedoColor.
				const float GlobalCoverage = FMath::Lerp(-0.32f, 0.90f, FMath::Clamp(Modifier.CloudCoverage, 0.0f, 1.0f));
				const float GlobalDensity = FMath::Lerp(0.035f, 0.088f, FMath::Clamp(Modifier.CloudDensity, 0.0f, 1.0f));
				const float StormWeight = FMath::Clamp((Modifier.CloudDarkness - 0.25f) / 0.65f, 0.0f, 1.0f);
				const FLinearColor CloudAlbedo = FMath::Lerp(
					FMath::Lerp(FLinearColor(0.98f, 0.98f, 0.98f, 0.5f), FLinearColor(0.68f, 0.72f, 0.78f, 0.5f), Modifier.CloudDarkness),
					FLinearColor(0.85f, 0.28f, 0.12f, 0.5f), BlowoutWeight);
				const FLinearColor StormAlbedo = FMath::Lerp(
					FLinearColor(0.36f, 0.40f, 0.45f, 0.35f),
					FLinearColor(0.72f, 0.16f, 0.06f, 0.35f), BlowoutWeight);

				float ParameterValue = 0.0f;
				FLinearColor ParameterColor = FLinearColor::White;
				if (GetCloudScalarDefault(VolumetricCloudMaterial, TEXT("Cloud_GlobalCoverage"), ParameterValue))
				{
					VolumetricCloudMaterialDynamic->SetScalarParameterValue(TEXT("Cloud_GlobalCoverage"), GlobalCoverage);
				}
				if (GetCloudScalarDefault(VolumetricCloudMaterial, TEXT("Cloud_GlobalDensity"), ParameterValue))
				{
					VolumetricCloudMaterialDynamic->SetScalarParameterValue(TEXT("Cloud_GlobalDensity"), GlobalDensity);
				}
				if (GetCloudScalarDefault(VolumetricCloudMaterial, TEXT("StormClouds"), ParameterValue))
				{
					VolumetricCloudMaterialDynamic->SetScalarParameterValue(TEXT("StormClouds"), FMath::Max(StormWeight, BlowoutWeight * 0.9f));
				}
				if (GetCloudVectorDefault(VolumetricCloudMaterial, TEXT("Cloud_AlbedoColor"), ParameterColor))
				{
					VolumetricCloudMaterialDynamic->SetVectorParameterValue(TEXT("Cloud_AlbedoColor"), CloudAlbedo);
				}
				if (GetCloudVectorDefault(VolumetricCloudMaterial, TEXT("Storm_AlbedoColor"), ParameterColor))
				{
					VolumetricCloudMaterialDynamic->SetVectorParameterValue(TEXT("Storm_AlbedoColor"), StormAlbedo);
				}
			}
		}
	}
	bHasAppliedRenderState = true;

	// Rain is physically gated by cloud cover so it can never fall from a clear/sunny sky.
	const float RainCloudGate = FMath::SmoothStep(0.60f, 0.78f, Modifier.CloudCoverage);
	const float EffectiveRainSpawnRate = Modifier.RainSpawnRate * RainCloudGate;
	const float EffectiveRainIntensity = Modifier.RainIntensity * RainCloudGate;
	const bool bRainActive = EffectiveRainSpawnRate >= 40.0f;
	if (RainNiagaraComponent && RainNiagaraComponent->GetAsset())
	{
		if (bRainActive && GetNetMode() != NM_DedicatedServer)
		{
			// Modulate rain brightness slightly by time of day so night rain isn't neon bright.
			const float RainDayBrightness = FMath::Lerp(0.35f, 1.0f, TimeOfDay.DayFactor);
			const FLinearColor EffectiveRainColor(
				Modifier.RainColor.R * RainDayBrightness,
				Modifier.RainColor.G * RainDayBrightness,
				Modifier.RainColor.B * RainDayBrightness,
				Modifier.RainColor.A);

			RainNiagaraComponent->SetVariableLinearColor(RainColorParameterName, EffectiveRainColor);
			RainNiagaraComponent->SetVariableFloat(RainIntensityParameterName, EffectiveRainIntensity);
			RainNiagaraComponent->SetVariableFloat(RainSpawnRateParameterName, EffectiveRainSpawnRate);
			RainNiagaraComponent->SetVariableVec3(RainVelocityParameterName, Modifier.RainVelocity);
			if (!RainNiagaraComponent->IsActive())
			{
				RainNiagaraComponent->Activate(false);
			}
		}
		else if (RainNiagaraComponent->IsActive())
		{
			RainNiagaraComponent->SetVariableFloat(RainSpawnRateParameterName, 0.0f);
			RainNiagaraComponent->SetVariableFloat(RainIntensityParameterName, 0.0f);
			RainNiagaraComponent->Deactivate();
		}
	}
}

bool AWeatherActor::StartDayCycle(int32 DayLengthMinutes)
{
	if (!HasAuthority() || !IsWeatherReady())
	{
		UE_LOG(LogStalkerWeather, Error, TEXT("Cannot start day cycle before weather initialization"));
		return false;
	}
	QuarterDayDuration = FMath::Clamp(DayLengthMinutes, 1, 1440) * 60 / 4;
	AdvanceDayCycle();
	return GetWorldTimerManager().IsTimerActive(DayCycleTimer);
}

void AWeatherActor::AdvanceDayCycle()
{
	// A timer can fire between samples. Preserve the exact endpoint across successive days.
	RefreshWeather(Forecast.ServerStartTime + Forecast.Duration);
	AddTime(FTimecode(6, 0, 0, 0, false), QuarterDayDuration);
}

void AWeatherActor::AddTime(FTimecode Time, int32 SecondsForChange)
{
	if (!HasAuthority() || (!WeatherTimeline::IsTimeOfDay(Time)
		&& !(Time.Hours == 24 && Time.Minutes == 0 && Time.Seconds == 0)))
	{
		return;
	}
	const int32 End = GetCurrentTime() + USMPFunctions::TimecodeToSeconds(Time);
	SetTimeOfDay(USMPFunctions::SecondsToTimecode(End), SecondsForChange, End >= USMPFunctions::SECONDS_IN_DAY);
}

void AWeatherActor::SetTimeOfDay(FTimecode FinalTime, int32 SecondsForChange, bool bForceNextDay)
{
	if (!HasAuthority() || AllowedWeathers.IsEmpty() || !WeatherTimeline::IsTimeOfDay(FinalTime))
	{
		return;
	}

	FWeatherForecast Next = WeatherTimeline::BeginForecast(Forecast, CurrentIndex, GetCurrentTime(),
		USMPFunctions::TimecodeToSeconds(FinalTime), SecondsForChange, bForceNextDay);
	Next.Seed = FMath::Rand();
	Next.ServerStartTime = GetWorld()->GetTimeSeconds();

	if (!WeatherTimeline::Generate(Next, Weathers, AllowedWeathers))
	{
		UE_LOG(LogStalkerWeather, Error, TEXT("%s failed to generate weather"), *GetName());
		return;
	}
	Forecast = MoveTemp(Next);
	OnRep_Forecast();
	if (QuarterDayDuration > 0 && IsWeatherReady())
	{
		GetWorldTimerManager().SetTimer(DayCycleTimer, this, &AWeatherActor::AdvanceDayCycle, Forecast.Duration, false);
	}
}

void AWeatherActor::OverrideWeatherNormal(const TArray<FString>& Types, FTimecode StartTime,
	const TArray<FTimecode>& Times, FTimecode EndTime, bool bKeepSun)
{
	if (!HasAuthority() || Types.Num() != Times.Num())
	{
		return;
	}

	TArray<FWeatherForecastKey> Middle;
	for (int32 Index = 0; Index < Types.Num(); ++Index)
	{
		const FNormalWeatherTypeData* Profile = Weathers.Find(Types[Index]);
		if (!Profile || !WeatherTimeline::IsUsable(*Profile) || !WeatherTimeline::IsTimeOfDay(Times[Index]))
		{
			return;
		}
		FWeatherForecastKey& Key = Middle.AddDefaulted_GetRef();
		Key.Type = Types[Index];
		Key.Data = WeatherTimeline::At(*Profile, USMPFunctions::TimecodeToSeconds(Times[Index]));
		Key.Data.StartTime = Times[Index];
	}
	ApplyOverride(StartTime, Middle, EndTime, bKeepSun);
}

void AWeatherActor::OverrideWeatherSpecial(FString WeatherType, FTimecode StartTime, FTimecode StartFullTime,
	FTimecode EndFullTime, FTimecode EndTime)
{
	if (!HasAuthority())
	{
		return;
	}

	// Unify legacy blowout_day / blowout_night into a single time-of-day-agnostic blowout modifier.
	const bool bIsBlowout = WeatherType.StartsWith(TEXT("blowout"));
	const FSpecialWeatherTypeData* Special = SpecialWeathers.Find(WeatherType);
	if (!Special && bIsBlowout)
	{
		Special = SpecialWeathers.Find(TEXT("blowout_day"));
		if (!Special)
		{
			Special = SpecialWeathers.Find(TEXT("blowout_night"));
		}
	}

	TArray<FWeatherForecastKey> Middle;
	if (Special && Special->Hours.Num() >= 2 && Special->Hours.Num() == Special->WeatherTypes.Num())
	{
		TArray<FWeatherTimeOfDayData> Scaled = Special->Hours;
		if (!WeatherTimeline::ScaleSpecialWeather(Scaled, StartFullTime, EndFullTime))
		{
			return;
		}
		for (int32 Index = 0; Index < Scaled.Num(); ++Index)
		{
			FWeatherForecastKey& Key = Middle.AddDefaulted_GetRef();
			Key.Type = bIsBlowout ? TEXT("blowout") : Special->WeatherTypes[Index];
			Key.Data = Scaled[Index];
		}
	}
	else if (bIsBlowout && WeatherTimeline::IsTimeOfDay(StartFullTime) && WeatherTimeline::IsTimeOfDay(EndFullTime))
	{
		FWeatherForecastKey& StartKey = Middle.AddDefaulted_GetRef();
		StartKey.Type = TEXT("blowout");
		StartKey.Data.StartTime = StartFullTime;

		FWeatherForecastKey& EndKey = Middle.AddDefaulted_GetRef();
		EndKey.Type = TEXT("blowout");
		EndKey.Data.StartTime = EndFullTime;
	}
	else
	{
		return;
	}
	ApplyOverride(StartTime, Middle, EndTime, true);
}

void AWeatherActor::ApplyOverride(FTimecode Start, const TArray<FWeatherForecastKey>& Middle, FTimecode End, bool bKeepSun)
{
	if (!IsWeatherReady() || Middle.IsEmpty() || AllowedWeathers.IsEmpty()
		|| !WeatherTimeline::IsTimeOfDay(Start) || !WeatherTimeline::IsTimeOfDay(End))
	{
		return;
	}

	// Sample both boundaries against the same unmodified schedule, even when the
	// requested transition ends beyond this quarter-day. Keep the clock unchanged.
	const int32 From = WeatherTimeline::AtOrAfter(KeySeconds[0], Start);
	const int32 To = WeatherTimeline::AtOrAfter(From, End);
	FWeatherForecast Next = Forecast;
	Next.EndSecond = FMath::Max(Next.EndSecond, To);
	TArray<int32> Times;
	if (From == To || !WeatherTimeline::Generate(Next, Weathers, AllowedWeathers)
		|| !WeatherTimeline::GetKeySeconds(Next, Times))
	{
		return;
	}
	Next.EndSecond = Forecast.EndSecond;
	auto Sample = [this, &Next, &Times, From](FTimecode Time, bool bStart)
	{
		const int32 Index = WeatherTimeline::FindInterval(Times, WeatherTimeline::AtOrAfter(From, Time));
		check(Index != INDEX_NONE);
		FWeatherForecastKey Key;
		Key.Type = Next.Keys[bStart ? Index : Index + 1].Type;
		Key.Data = LerpWeatherF(Next.Keys[Index].Data, Next.Keys[Index + 1].Data, USMPFunctions::TimecodeToSeconds(Time));
		Key.Data.StartTime = Time;
		return Key;
	};

	TArray<FWeatherForecastKey> Replacement;
	Replacement.Add(Sample(Start, true));
	int32 Previous = From;
	for (int32 Index = 0; Index < Middle.Num(); ++Index)
	{
		const FTimecode Time = Middle[Index].Data.StartTime;
		const int32 Second = WeatherTimeline::AtOrAfter(From, Time);
		if (Second < Previous || Second > To) { return; }
		Previous = Second;
		FWeatherForecastKey& Key = Replacement.Add_GetRef(Middle[Index]);
		if (bKeepSun || Index == 0 || Index == Middle.Num() - 1)
		{
			const FWeatherForecastKey Sun = Sample(Time, true);
			Key.Data.SunLongitude = Sun.Data.SunLongitude;
			Key.Data.SunAltitude = Sun.Data.SunAltitude;
		}
	}
	Replacement.Add(Sample(End, false));
	if (WeatherTimeline::Replace(Next, Times, Replacement) && WeatherTimeline::GetKeySeconds(Next, Times))
	{
		Forecast = MoveTemp(Next);
		OnRep_Forecast();
	}
}

void AWeatherActor::AttachRainToCamera(APlayerCameraManager* CameraManager)
{
	AttachedCamera = CameraManager;
}

float AWeatherActor::GetFogMaxOpacity()
{
	return ExponentialHeightFog->FogMaxOpacity;
}

void AWeatherActor::SetFogMaxOpacity(float Opacity)
{
	ExponentialHeightFog->SetFogMaxOpacity(Opacity);
}

TArray<FString> AWeatherActor::GetNormalWeatherTypes()
{
	TArray<FString> WeatherTypes;
	Weathers.GetKeys(WeatherTypes);
	return WeatherTypes;
}

TArray<FString> AWeatherActor::GetSpecialWeathersTypes()
{
	TArray<FString> WeatherTypes;
	bool bHasBlowout = false;
	for (const TPair<FString, FSpecialWeatherTypeData>& Pair : SpecialWeathers)
	{
		if (Pair.Key.StartsWith(TEXT("blowout")))
		{
			bHasBlowout = true;
		}
		else
		{
			WeatherTypes.Add(Pair.Key);
		}
	}
	if (bHasBlowout || WeatherTypes.IsEmpty())
	{
		WeatherTypes.Add(TEXT("blowout"));
	}
	return WeatherTypes;
}

FWeatherTimeOfDayData AWeatherActor::LerpWeatherF(const FWeatherTimeOfDayData& WeatherBefore, const FWeatherTimeOfDayData& WeatherAfter, float Time)
{
	const float Alpha = WeatherTimeline::Blend(WeatherBefore.StartTime, WeatherAfter.StartTime, Time);

	FWeatherTimeOfDayData ReturnWeather;

	ReturnWeather.StartTime = USMPFunctions::SecondsToTimecode(Time);

	ReturnWeather.SunLongitude = UKismetMathLibrary::Lerp(WeatherBefore.SunLongitude, WeatherAfter.SunLongitude, Alpha);
	ReturnWeather.SunAltitude = UKismetMathLibrary::Lerp(WeatherBefore.SunAltitude, WeatherAfter.SunAltitude, Alpha);
	ReturnWeather.SunLightColor = UKismetMathLibrary::LinearColorLerp(WeatherBefore.SunLightColor, WeatherAfter.SunLightColor, Alpha);
	ReturnWeather.SunLightIntensity = UKismetMathLibrary::Lerp(WeatherBefore.SunLightIntensity, WeatherAfter.SunLightIntensity, Alpha);

	ReturnWeather.SkyColor = UKismetMathLibrary::LinearColorLerp(WeatherBefore.SkyColor, WeatherAfter.SkyColor, Alpha);
	ReturnWeather.SkyLightColor = UKismetMathLibrary::LinearColorLerp(WeatherBefore.SkyLightColor, WeatherAfter.SkyLightColor, Alpha);
	ReturnWeather.SkyLightIntensity = UKismetMathLibrary::Lerp(WeatherBefore.SkyLightIntensity, WeatherAfter.SkyLightIntensity, Alpha);

	ReturnWeather.FogColor = UKismetMathLibrary::LinearColorLerp(WeatherBefore.FogColor, WeatherAfter.FogColor, Alpha);
	ReturnWeather.FogDensity = UKismetMathLibrary::Lerp(WeatherBefore.FogDensity, WeatherAfter.FogDensity, Alpha);
	ReturnWeather.FogHeightFalloff = UKismetMathLibrary::Lerp(WeatherBefore.FogHeightFalloff, WeatherAfter.FogHeightFalloff, Alpha);

	ReturnWeather.RainColor = UKismetMathLibrary::LinearColorLerp(WeatherBefore.RainColor, WeatherAfter.RainColor, Alpha);
	ReturnWeather.RainIntensity = UKismetMathLibrary::Lerp(WeatherBefore.RainIntensity, WeatherAfter.RainIntensity, Alpha);
	ReturnWeather.RainVelocity = UKismetMathLibrary::VLerp(WeatherBefore.RainVelocity, WeatherAfter.RainVelocity, Alpha);

	ReturnWeather.Wetness = UKismetMathLibrary::Lerp(WeatherBefore.Wetness, WeatherAfter.Wetness, Alpha);
	ReturnWeather.WindIntensity = UKismetMathLibrary::Lerp(WeatherBefore.WindIntensity, WeatherAfter.WindIntensity, Alpha);

	return ReturnWeather;
}
