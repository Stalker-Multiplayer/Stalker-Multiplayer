#include "WeatherActor.h"
#include "StalkerMP/DevTools/ZatonBenchmark.h"
#include "WeatherTimeline.h"
#include "StalkerMP/StalkerMP.h"

#include "StalkerMP/Levels/WorldAmbientEffectManager.h"
#include "StalkerMP/SMPFunctions.h"
#include "StalkerMP/StalkerMPGameInstance.h"

#include "Components/StaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Particles/ParticleSystemComponent.h"
#include "GameFramework/GameStateBase.h"
#include "TimerManager.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Kismet/KismetMathLibrary.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"




const FString AWeatherActor::ALLOWED_WEATHERS_SETTING_KEY = "Weathers";
const FString AWeatherActor::DEFAULT_ALLOWED_WEATHERS = "clear,partly,cloudy,drizzle,rainy,thunder,light_fog,heavy_fog";


AWeatherActor::AWeatherActor()
{
	PrimaryActorTick.bAllowTickOnDedicatedServer = true;
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

	DefaultComponent = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultComponent"));
	DefaultComponent->SetMobility(EComponentMobility::Static);
	RootComponent = DefaultComponent;

	SkyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SkyMesh"));
	SkyMesh->SetMobility(EComponentMobility::Static);
	SkyMesh->SetCollisionProfileName(TEXT("NoCollision"));
	SkyMesh->SetCastShadow(false);
	SkyMesh->SetVisibility(false);
	SkyMesh->SetHiddenInGame(true);
	SkyMesh->SetupAttachment(RootComponent);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->SourceType = ESkyLightSourceType::SLS_CapturedScene;
	SkyLight->CastShadows = true;
	SkyLight->bRealTimeCapture = true;
	SkyLight->SetupAttachment(RootComponent);

	SunLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("SunLight"));
	SunLight->SetMobility(EComponentMobility::Movable);
	SunLight->bEnableLightShaftBloom = true;
	SunLight->Intensity = 2.0;
	SunLight->BloomScale = 0.025f;
	SunLight->BloomMaxBrightness = 10;
	SunLight->bUseRayTracedDistanceFieldShadows = true;
	SunLight->DistanceFieldShadowDistance = 200000;
	SunLight->SetAtmosphereSunLight(true);
	SunLight->SetAtmosphereSunLightIndex(0);
	SunLight->bCastCloudShadows = true;
	SunLight->SetupAttachment(RootComponent);

	VolumetricCloud = CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("VolumetricCloud"));
	VolumetricCloud->SetMobility(EComponentMobility::Movable);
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

	RainParticleSystem = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("RainParticleSystem"));
	RainParticleSystem->SetMobility(EComponentMobility::Movable);
	RainParticleSystem->SetAbsolute(false, false, true);
	RainParticleSystem->SetupAttachment(RootComponent);

	RainDepthCaptureComponent2D = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("RainDepthCaptureComponent2D"));
	RainDepthCaptureComponent2D->SetMobility(EComponentMobility::Movable);
	RainDepthCaptureComponent2D->SetAbsolute(false, false, true);
	RainDepthCaptureComponent2D->SetRelativeRotation(FRotator(-90, 0, 0).Quaternion());
	RainDepthCaptureComponent2D->SetRelativeLocation(FVector(0, 0, 2560));
	RainDepthCaptureComponent2D->ProjectionType = ECameraProjectionMode::Orthographic;
	RainDepthCaptureComponent2D->OrthoWidth = 4096;
	RainDepthCaptureComponent2D->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;
	RainDepthCaptureComponent2D->CaptureSource = ESceneCaptureSource::SCS_SceneDepth;
	RainDepthCaptureComponent2D->bCaptureEveryFrame = true;
	RainDepthCaptureComponent2D->bCaptureOnMovement = false;
	RainDepthCaptureComponent2D->MaxViewDistanceOverride = 2560;
	RainDepthCaptureComponent2D->PostProcessSettings.BloomIntensity = 0;
	RainDepthCaptureComponent2D->PostProcessSettings.LensFlareIntensity = 0;
	RainDepthCaptureComponent2D->PostProcessSettings.VignetteIntensity = 0;
	RainDepthCaptureComponent2D->PostProcessSettings.AmbientCubemapIntensity = 0;
	RainDepthCaptureComponent2D->PostProcessSettings.AmbientOcclusionIntensity = 0;
	RainDepthCaptureComponent2D->PostProcessSettings.RayTracingAO = false;
	RainDepthCaptureComponent2D->PostProcessSettings.IndirectLightingIntensity = 0;
	RainDepthCaptureComponent2D->PostProcessSettings.MotionBlurAmount = 0;
	RainDepthCaptureComponent2D->PostProcessSettings.ScreenSpaceReflectionIntensity = 0;
	RainDepthCaptureComponent2D->ShowFlags.AntiAliasing = false;
	RainDepthCaptureComponent2D->ShowFlags.Atmosphere = false;
	RainDepthCaptureComponent2D->ShowFlags.BSP = true;
	RainDepthCaptureComponent2D->ShowFlags.Decals = false;
	RainDepthCaptureComponent2D->ShowFlags.Fog = false;
	RainDepthCaptureComponent2D->ShowFlags.Landscape = true;
	RainDepthCaptureComponent2D->ShowFlags.Particles = false;
	RainDepthCaptureComponent2D->ShowFlags.SkeletalMeshes = true;
	RainDepthCaptureComponent2D->ShowFlags.StaticMeshes = true;
	RainDepthCaptureComponent2D->ShowFlags.Translucency = true;
	RainDepthCaptureComponent2D->ShowFlags.DeferredLighting = false;
	RainDepthCaptureComponent2D->ShowFlags.InstancedFoliage = false;
	RainDepthCaptureComponent2D->ShowFlags.InstancedGrass = false;
	RainDepthCaptureComponent2D->ShowFlags.InstancedStaticMeshes = true;
	RainDepthCaptureComponent2D->ShowFlags.Paper2DSprites = false;
	RainDepthCaptureComponent2D->ShowFlags.TextRender = false;
	RainDepthCaptureComponent2D->ShowFlags.TemporalAA = false;
	RainDepthCaptureComponent2D->ShowFlags.Bloom = false;
	RainDepthCaptureComponent2D->ShowFlags.EyeAdaptation = false;
	RainDepthCaptureComponent2D->ShowFlags.MotionBlur = false;
	RainDepthCaptureComponent2D->ShowFlags.SkyLighting = false;
	RainDepthCaptureComponent2D->ShowFlags.AmbientOcclusion = false;
	RainDepthCaptureComponent2D->ShowFlags.DynamicShadows = false;
	RainDepthCaptureComponent2D->ShowFlags.AmbientCubemap = false;
	RainDepthCaptureComponent2D->ShowFlags.DistanceFieldAO = false;
	RainDepthCaptureComponent2D->ShowFlags.LightFunctions = false;
	RainDepthCaptureComponent2D->ShowFlags.LightShafts = false;
	RainDepthCaptureComponent2D->ShowFlags.ReflectionEnvironment = false;
	RainDepthCaptureComponent2D->ShowFlags.ScreenSpaceReflections = false;
	RainDepthCaptureComponent2D->ShowFlags.TexturedLightProfiles = false;
	RainDepthCaptureComponent2D->ShowFlags.VolumetricFog = false;
	RainDepthCaptureComponent2D->ShowFlags.Game = false;
	RainDepthCaptureComponent2D->ShowFlags.Lighting = false;
	RainDepthCaptureComponent2D->ShowFlags.PostProcessing = false;
	RainDepthCaptureComponent2D->SetupAttachment(RainParticleSystem);
}

void AWeatherActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AWeatherActor, Forecast);
}

void AWeatherActor::BeginPlay()
{
	Super::BeginPlay();
	if (!bUseLegacySkyMesh && GetNetMode() != NM_DedicatedServer)
	{
		SkyAtmosphere = NewObject<USkyAtmosphereComponent>(this, TEXT("SkyAtmosphere"));
		SkyAtmosphere->SetupAttachment(RootComponent);
		SkyAtmosphere->RegisterComponent();

		// WeatherActorBP was authored in UE4 and can overwrite these component
		// properties while it is deserialized. Restore the UE5 atmosphere links
		// after the Blueprint components have loaded.
		SunLight->SetAtmosphereSunLight(true);
		SunLight->SetAtmosphereSunLightIndex(0);
		SunLight->bCastCloudShadows = true;
		SunLight->MarkRenderStateDirty();
		SkyAtmosphere->SetGroundAlbedo(FColor(95, 100, 88));
	}
	SkyLight->SetRealTimeCapture(true);
	SkyLight->SetCastShadows(true);
	SkyLight->MinOcclusion = 0.2f;
	SkyLight->bLowerHemisphereIsBlack = false;
	SkyLight->LowerHemisphereColor = FLinearColor(0.08f, 0.09f, 0.08f, 1.0f);
	SkyLight->MarkRenderStateDirty();
	if (!bUseLegacySkyMesh)
	{
		SkyMesh->SetVisibility(false);
		SkyMesh->SetHiddenInGame(true);
	}

	if (GetNetMode() == NM_DedicatedServer)
	{
		RainParticleSystem->Deactivate();
		RainDepthCaptureComponent2D->Deactivate();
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
			VolumetricCloud->SetMaterial(VolumetricCloudMaterial);
		}
	}

	if (HasAuthority())
	{
		UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
		const FString Config = Settings ? Settings->GetStringSettingValue(ESettingsType::Server,
			ALLOWED_WEATHERS_SETTING_KEY, DEFAULT_ALLOWED_WEATHERS) : DEFAULT_ALLOWED_WEATHERS;
		TArray<FString> ConfiguredWeathers;
		Config.ParseIntoArray(ConfiguredWeathers, TEXT(","), true);
		const bool bBenchmark = ZatonBenchmark::IsEnabled(GetWorld());
		if (bBenchmark)
		{
			ConfiguredWeathers = { TEXT("clear") };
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
		RainParticleSystem->SetWorldLocation(Camera->GetCameraLocation() + Camera->GetVelocity());
		UKismetMaterialLibrary::SetVectorParameterValue(GetWorld(), MaterialParameterCollection,
			RainEmitterLocationParameterName, FLinearColor(RainDepthCaptureComponent2D->GetComponentLocation()));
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
	FWeatherTimeOfDayData LerpedWeather = LerpWeatherF(WeatherData, NextWeatherData, Time);
	if (bAdjustDaylight)
	{
		AdjustDaylight(LerpedWeather);
	}

	FRotator SunRotation = FRotator(LerpedWeather.SunLongitude, 0, 0);
	FRotator SunAltitudeRotation = FRotator(0, LerpedWeather.SunAltitude, 0);

	FQuat CurrentSunRotation = SunAltitudeRotation.Quaternion() * SunRotation.Quaternion();

	if (!bUseLegacySkyMesh)
	{
		SkyMesh->SetVisibility(false);
		SkyMesh->SetHiddenInGame(true);
	}
	else if (!SkyMaterialDynamic)
	{
		SkyMaterialDynamic = UKismetMaterialLibrary::CreateDynamicMaterialInstance(GetWorld(), SkyMaterial);
		SkyMesh->SetMaterial(0, SkyMaterialDynamic);
	}
	if (bUseLegacySkyMesh && SkyMaterialDynamic)
	{
		if (WeatherData.SkyCubemap)
		{
			SkyMaterialDynamic->SetTextureParameterValue(CurrentSkyTextureParameterName, (UTexture*)WeatherData.SkyCubemap);
		}
		if (NextWeatherData.SkyCubemap)
		{
			SkyMaterialDynamic->SetTextureParameterValue(NextSkyTextureParameterName, (UTexture*)NextWeatherData.SkyCubemap);
		}
		SkyMaterialDynamic->SetScalarParameterValue(LerpParameterName, WeatherLerpValue);
		SkyMaterialDynamic->SetVectorParameterValue(SunLightColorParameterName, LerpedWeather.SunLightColor);
		SkyMaterialDynamic->SetVectorParameterValue(SkyColorParameterName, LerpedWeather.SkyColor);
	}

	UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), MaterialParameterCollection, WetnessParameterName, LerpedWeather.Wetness);
	UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), MaterialParameterCollection, WindIntensityParameterName, LerpedWeather.WindIntensity);
	UKismetMaterialLibrary::SetVectorParameterValue(GetWorld(), MaterialParameterCollection, SunLightVectorParameterName, FLinearColor(CurrentSunRotation.Vector()));
	UKismetMaterialLibrary::SetVectorParameterValue(GetWorld(), MaterialParameterCollection, SunLightColorParameterName, LerpedWeather.SunLightColor);
	UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), MaterialParameterCollection, SunLightIntensityParameterName, LerpedWeather.SunLightIntensity);

	SunLight->SetWorldRotation(CurrentSunRotation);
	// Weather tables retain their legacy UE4 values. Keep them as the source of
	// truth while mapping direct light into UE5's physical-ish scale.
	const float SunIntensity = FMath::Clamp(LerpedWeather.SunLightIntensity * 6.0f, 0.0f, 10.0f);
	SunLight->SetIntensity(SunIntensity);
	SunLight->SetLightColor(LerpedWeather.SunLightColor);

	const float SkyIntensity = !bUseLegacySkyMesh
		? FMath::Clamp(LerpedWeather.SkyLightIntensity / 35.0f, 0.4f, 1.1f)
		: FMath::Clamp(LerpedWeather.SkyLightIntensity / 35.0f, 0.25f, 1.15f);
	SkyLight->SetIntensity(SkyIntensity);
	SkyLight->SetLightColor(!bUseLegacySkyMesh ? FLinearColor::White : LerpedWeather.SkyLightColor);

	const float FogDensity = !bUseLegacySkyMesh
		? FMath::Clamp(LerpedWeather.FogDensity * 0.4f, 0.0005f, 0.04f)
		: LerpedWeather.FogDensity;
	ExponentialHeightFog->SetFogDensity(FogDensity);
	ExponentialHeightFog->SetFogHeightFalloff(LerpedWeather.FogHeightFalloff);
	ExponentialHeightFog->SetFogInscatteringColor(!bUseLegacySkyMesh
		? LerpedWeather.FogColor * 0.45f
		: LerpedWeather.FogColor);
	ExponentialHeightFog->bEnableVolumetricFog = true;

	const float BlowoutWeight = FMath::Lerp(
		GetCurrentWeatherType().StartsWith(TEXT("blowout")) ? 1.0f : 0.0f,
		GetNextWeatherType().StartsWith(TEXT("blowout")) ? 1.0f : 0.0f,
		FMath::Clamp(WeatherLerpValue, 0.0f, 1.0f));
	if (SkyAtmosphere)
	{
		const FLinearColor NaturalRayleigh(0.175287f, 0.409607f, 1.0f, 1.0f);
		const FLinearColor BlowoutRayleigh(1.0f, 0.18f, 0.05f, 1.0f);
		const FLinearColor NaturalMie(1.0f, 1.0f, 1.0f, 1.0f);
		const FLinearColor BlowoutMie(1.0f, 0.25f, 0.08f, 1.0f);
		SkyAtmosphere->SetRayleighScattering(FMath::Lerp(NaturalRayleigh, BlowoutRayleigh, BlowoutWeight));
		SkyAtmosphere->SetRayleighScatteringScale(FMath::Lerp(0.0331f, 0.055f, BlowoutWeight));
		SkyAtmosphere->SetMieScattering(FMath::Lerp(NaturalMie, BlowoutMie, BlowoutWeight));
		SkyAtmosphere->SetMieScatteringScale(FMath::Lerp(0.003996f, 0.015f, BlowoutWeight));
	}

	if (VolumetricCloud)
	{
		const bool bDedicatedServer = GetNetMode() == NM_DedicatedServer;
		VolumetricCloud->SetVisibility(!bDedicatedServer);
		VolumetricCloud->SetHiddenInGame(bDedicatedServer);
		if (VolumetricCloudMaterial)
		{
			VolumetricCloud->SetMaterial(VolumetricCloudMaterial);
		}
	}

	RainParticleSystem->SetColorParameter(RainColorParameterName, LerpedWeather.RainColor);
	RainParticleSystem->SetFloatParameter(RainIntensityParameterName, LerpedWeather.RainIntensity);
	RainParticleSystem->SetVectorParameter(RainVelocityParameterName, LerpedWeather.RainVelocity);

	if (LerpedWeather.RainIntensity > 0 || LerpedWeather.Wetness > 0)
	{
		RainDepthCaptureComponent2D->Activate();
	}
	else
	{
		RainDepthCaptureComponent2D->Deactivate();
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
	const FSpecialWeatherTypeData* Special = SpecialWeathers.Find(WeatherType);
	if (!HasAuthority() || !Special || Special->Hours.Num() != Special->WeatherTypes.Num())
	{
		return;
	}
	TArray<FWeatherTimeOfDayData> Scaled = Special->Hours;
	if (!WeatherTimeline::ScaleSpecialWeather(Scaled, StartFullTime, EndFullTime))
	{
		return;
	}
	TArray<FWeatherForecastKey> Middle;
	for (int32 Index = 0; Index < Scaled.Num(); ++Index)
	{
		FWeatherForecastKey& Key = Middle.AddDefaulted_GetRef();
		Key.Type = Special->WeatherTypes[Index];
		Key.Data = Scaled[Index];
	}
	ApplyOverride(StartTime, Middle, EndTime, false);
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
	SpecialWeathers.GetKeys(WeatherTypes);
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

	if (Alpha < 0.5)
	{
		ReturnWeather.SkyCubemap = WeatherBefore.SkyCubemap;
	}
	else
	{
		ReturnWeather.SkyCubemap = WeatherAfter.SkyCubemap;
	}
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
