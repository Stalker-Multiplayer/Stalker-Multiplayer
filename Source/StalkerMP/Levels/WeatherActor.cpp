// Fill out your copyright notice in the Description page of Project Settings.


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
#include "Components/SceneCaptureComponent2D.h"
#include "Particles/ParticleSystemComponent.h"
#include "Curves/CurveFloat.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Kismet/KismetMathLibrary.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"



const FString AWeatherActor::ALLOWED_WEATHERS_SETTING_KEY = "Weathers";
const FString AWeatherActor::DEFAULT_ALLOWED_WEATHERS = "clear,partly,cloudy,drizzle,rainy,thunder,light_fog,heavy_fog";


AWeatherActor::AWeatherActor()
{
	PrimaryActorTick.bAllowTickOnDedicatedServer = false;
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetNetCullDistanceSquared(40000000000.0f);

	DefaultComponent = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultComponent"));
	DefaultComponent->SetMobility(EComponentMobility::Static);
	RootComponent = DefaultComponent;

	SkyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SkyMesh"));
	SkyMesh->SetMobility(EComponentMobility::Static);
	SkyMesh->SetCollisionProfileName(TEXT("NoCollision"));
	SkyMesh->SetCastShadow(false);
	SkyMesh->SetupAttachment(RootComponent);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->SourceType = ESkyLightSourceType::SLS_CapturedScene;
	SkyLight->CastShadows = false;
	SkyLight->SetupAttachment(RootComponent);

	SunLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("SunLight"));
	SunLight->SetMobility(EComponentMobility::Movable);
	SunLight->bEnableLightShaftBloom = true;
	SunLight->Intensity = 2.0;
	SunLight->BloomScale = 0.025f;
	SunLight->BloomMaxBrightness = 10;
	SunLight->bUseRayTracedDistanceFieldShadows = true;
	SunLight->DistanceFieldShadowDistance = 200000;
	SunLight->SetupAttachment(RootComponent);

	ExponentialHeightFog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("ExponentialHeightFog"));
	ExponentialHeightFog->SetMobility(EComponentMobility::Static);
	ExponentialHeightFog->SetAbsolute(false, false, true);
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

	DOREPLIFETIME_CONDITION(AWeatherActor, CurrentWeatherDatas, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AWeatherActor, CurrentWeatherTypes, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AWeatherActor, ChangingTimeRichCurve, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AWeatherActor, TimelineLength, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AWeatherActor, TimelinePosition, COND_InitialOnly);
}

void AWeatherActor::BeginPlay()
{
	Super::BeginPlay();

	ChangingWeatherTimeline = NewObject<UTimelineComponent>(this, FName("WeatherTimeline"));
	ChangingWeatherTimeline->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	this->BlueprintCreatedComponents.Add(ChangingWeatherTimeline); // Add to array so it gets saved
	ChangingWeatherTimeline->SetTimelineLengthMode(ETimelineLengthMode::TL_TimelineLength);
	ChangingWeatherTimeline->SetDirectionPropertyName(FName("TimelineDirection"));
	ChangingWeatherTimeline->SetLooping(false);
	ChangingWeatherTimeline->RegisterComponent();

	ChangingTimeCurve = NewObject<UCurveFloat>();
	FOnTimelineFloat onTimeChangeCallback;
	onTimeChangeCallback.BindUFunction(this, FName{ TEXT("ApplyCurrentWeatherTimeline") });
	ChangingWeatherTimeline->AddInterpFloat(ChangingTimeCurve, onTimeChangeCallback);

	if (GetNetMode() == NM_DedicatedServer)
	{
		RainParticleSystem->Deactivate();
		RainDepthCaptureComponent2D->Deactivate();
	}
	else if (GetWorld()->IsGameWorld())
	{
		const FString Map = UGameplayStatics::GetCurrentLevelName(this, true);
		bAdjustDaylight = Map == TEXT("Bar") || Map == TEXT("Zaton");
	}

	UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
	const FString Config = Settings ? Settings->GetStringSettingValue(ESettingsType::Server, ALLOWED_WEATHERS_SETTING_KEY, DEFAULT_ALLOWED_WEATHERS) : DEFAULT_ALLOWED_WEATHERS;
	TArray<FString> ConfiguredWeathers;
	Config.ParseIntoArray(ConfiguredWeathers, TEXT(","), true);
	const bool bBenchmark = ZatonBenchmark::IsEnabled(GetWorld());
	if (bBenchmark)
	{
		ConfiguredWeathers = { TEXT("clear") };
	}
	SetAllowedWeathers(ConfiguredWeathers);
	if (AllowedWeathers.Num() == 0)
	{
		UE_LOG(LogStalkerWeather, Warning, TEXT("%s has no usable weather data"), *GetName());
		return;
	}

	if (HasAuthority())
	{
		CurrentWeatherType = AllowedWeathers[FMath::RandHelper(AllowedWeathers.Num())];
		const FNormalWeatherTypeData* InitialWeather = Weathers.Find(CurrentWeatherType);
		if (!InitialWeather)
		{
			return;
		}

		TimelinePositionReplicated = true;
		TimelineLengthReplicated = true;
		ChangingTimeRichCurveReplicated = true;
		CurrentWeatherDatasReplicated = true;
		CurrentWeatherTypesReplicated = true;

		CurrentWeatherDatas = InitialWeather->Hours;
		for (int i = 0; i < CurrentWeatherDatas.Num(); i++)
		{
			CurrentWeatherTypes.Add(CurrentWeatherType);
		}

		// Consume the same random draws as the normal world before generating loot.
		const int Hour = UKismetMathLibrary::RandomInteger(24);
		const int Minute = UKismetMathLibrary::RandomInteger(60);
		const FTimecode Time(bBenchmark ? 12 : Hour, bBenchmark ? 0 : Minute, 0, 0, false);
		CurrentWeather = FindWeatherData(Time, CurrentWeatherType);
		NextWeather = FindNextWeatherData(Time, CurrentWeatherType);
		SetTimeOfDay(Time, 0, false);
	}
	else
	{
		OnEverythingReplicated();
	}

	AWorldAmbientEffectManager* WorldAmbientEffectManager = GetWorld()->SpawnActor<AWorldAmbientEffectManager>(AWorldAmbientEffectManager::StaticClass(), FActorSpawnParameters());
	if (WorldAmbientEffectManager)
	{
		WorldAmbientEffectManager->SetWeatherActor(this);
	}
}

void AWeatherActor::SetAllowedWeathers(const TArray<FString> &TheAllowedWeathers)
{
	auto IsUnavailable = [this](const FString& Type)
	{
		const FNormalWeatherTypeData* Data = Weathers.Find(Type);
		return !Data || Data->Hours.Num() == 0;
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
	if (AttachedCamera)
	{
		RainParticleSystem->SetWorldLocation(AttachedCamera->GetCameraLocation() + AttachedCamera->GetVelocity());
		UKismetMaterialLibrary::SetVectorParameterValue(GetWorld(), MaterialParameterCollection,
			RainEmitterLocationParameterName, FLinearColor(RainDepthCaptureComponent2D->GetComponentLocation()));
	}
}

void AWeatherActor::OnRep_TimelinePosition()
{
	TimelinePositionReplicated = true;
	OnEverythingReplicated();
}

void AWeatherActor::OnRep_TimelineLength()
{
	TimelineLengthReplicated = true;
	OnEverythingReplicated();
}

void AWeatherActor::OnRep_ChangingTimeRichCurve()
{
	ChangingTimeRichCurveReplicated = true;
	OnEverythingReplicated();
}

void AWeatherActor::OnRep_CurrentWeatherDatas()
{
	CurrentWeatherDatasReplicated = true;
	OnEverythingReplicated();
}

void AWeatherActor::OnRep_CurrentWeatherTypes()
{
	CurrentWeatherTypesReplicated = true;
	OnEverythingReplicated();
}

bool AWeatherActor::IsEverythingReplicated()
{
	return TimelinePositionReplicated && TimelineLengthReplicated && ChangingTimeRichCurveReplicated && CurrentWeatherDatasReplicated && CurrentWeatherTypesReplicated
		&& ChangingWeatherTimeline;
}

void AWeatherActor::OnEverythingReplicated()
{
	if (IsEverythingReplicated() && CurrentWeatherDatas.Num() >= 2 && CurrentWeatherTypes.Num() == CurrentWeatherDatas.Num())
	{
		CurrentWeather = CurrentWeatherDatas[0];
		CurrentWeatherType = CurrentWeatherTypes[0];
		NextWeather = CurrentWeatherDatas[1];
		NextWeatherType = CurrentWeatherTypes[1];
		WeatherDataIsReady = true;

		if (MissedGenerateWeatherRequest.StartTime >= 0)
		{
			Multicast_GenerateWeather_Implementation(MissedGenerateWeatherRequest);
		}
		else
		{
			ChangingTimeCurve->FloatCurve = ChangingTimeRichCurve;
			ChangingWeatherTimeline->SetTimelineLength(TimelineLength);
			ChangingWeatherTimeline->SetPlaybackPosition(TimelinePosition, false, true);
			ChangingWeatherTimeline->Play();
		}
	}
}

void AWeatherActor::ApplyCurrentWeatherTimeline(float Val)
{
	if (!WeatherDataIsReady || CurrentWeatherDatas.Num() < 2)
	{
		return;
	}
	TimelinePosition = ChangingWeatherTimeline->GetPlaybackPosition();

	while (CurrentWeatherDatas.Num() >= 2
		&& (
			(USMPFunctions::TimecodeToSeconds(NextWeather.StartTime) <= Val
				&& USMPFunctions::TimecodeToSeconds(CurrentWeather.StartTime) < USMPFunctions::TimecodeToSeconds(NextWeather.StartTime))
			||
			(USMPFunctions::TimecodeToSeconds(CurrentWeather.StartTime) > USMPFunctions::TimecodeToSeconds(NextWeather.StartTime)
				&& Val < USMPFunctions::TimecodeToSeconds(CurrentWeather.StartTime)
				&& Val >= USMPFunctions::TimecodeToSeconds(NextWeather.StartTime))
			||
			(Val < USMPFunctions::TimecodeToSeconds(CurrentWeather.StartTime)
			&& Val < USMPFunctions::TimecodeToSeconds(NextWeather.StartTime)))
		)
	{
		if (CurrentWeatherDatas.Num() > 2)
		{
			CurrentWeatherDatas.RemoveAt(0);
			CurrentWeatherTypes.RemoveAt(0);
		}

		CurrentWeather = CurrentWeatherDatas[0];
		CurrentWeatherType = CurrentWeatherTypes[0];
		NextWeather = CurrentWeatherDatas[1];
		NextWeatherType = CurrentWeatherTypes[1];

		if (CurrentWeatherDatas.Num() <= 2)
		{
			break;
		}
	}

	CurrentTime = Val;

	if (GetNetMode() != NM_DedicatedServer)
	{
		Update(Val, CurrentWeather, NextWeather);
	}
	else
	{
		// Replicated ambient effects need the blend even without rendering.
		WeatherLerpValue = CalculateWeatherLerpF(CurrentWeather.StartTime, NextWeather.StartTime, Val);
	}
}

void AWeatherActor::AdjustDaylight(FWeatherTimeOfDayData& Weather) const
{
	// The directional light also supplies moonlight. Fade the adjustment with the sky, fog and blowouts.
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
	FWeatherTimeOfDayData LerpedWeather = LerpWeatherF(WeatherData, NextWeatherData, Time);
	if (bAdjustDaylight)
	{
		AdjustDaylight(LerpedWeather);
	}

	FRotator SunRotation = FRotator(LerpedWeather.SunLongitude, 0, 0);
	FRotator SunAltitudeRotation = FRotator(0, LerpedWeather.SunAltitude, 0);

	FQuat CurrentSunRotation = SunAltitudeRotation.Quaternion() * SunRotation.Quaternion();

	if (!SkyMaterialDynamic)
	{
		SkyMaterialDynamic = UKismetMaterialLibrary::CreateDynamicMaterialInstance(GetWorld(), SkyMaterial);
		SkyMesh->SetMaterial(0, SkyMaterialDynamic);
	}
	if (WeatherData.SkyCubemap)
	{
		SkyMaterialDynamic->SetTextureParameterValue(CurrentSkyTextureParameterName, (UTexture*)WeatherData.SkyCubemap);
	}
	if (NextWeatherData.SkyCubemap)
	{
		SkyMaterialDynamic->SetTextureParameterValue(NextSkyTextureParameterName, (UTexture*)NextWeatherData.SkyCubemap);
		SkyMaterialDynamic->SetScalarParameterValue(LerpParameterName, WeatherLerpValue);
	}
	SkyMaterialDynamic->SetVectorParameterValue(SunLightColorParameterName, LerpedWeather.SunLightColor);
	SkyMaterialDynamic->SetVectorParameterValue(SkyColorParameterName, LerpedWeather.SkyColor);

	UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), MaterialParameterCollection, WetnessParameterName, LerpedWeather.Wetness);
	UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), MaterialParameterCollection, WindIntensityParameterName, LerpedWeather.WindIntensity);
	UKismetMaterialLibrary::SetVectorParameterValue(GetWorld(), MaterialParameterCollection, SunLightVectorParameterName, FLinearColor(CurrentSunRotation.Vector()));
	UKismetMaterialLibrary::SetVectorParameterValue(GetWorld(), MaterialParameterCollection, SunLightColorParameterName, LerpedWeather.SunLightColor);
	UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), MaterialParameterCollection, SunLightIntensityParameterName, LerpedWeather.SunLightIntensity);

	SunLight->SetWorldRotation(CurrentSunRotation);
	SunLight->SetIntensity(LerpedWeather.SunLightIntensity);
	SunLight->SetLightColor(LerpedWeather.SunLightColor);

	SkyLight->SetIntensity(LerpedWeather.SkyLightIntensity);
	SkyLight->SetLightColor(LerpedWeather.SkyLightColor);

	ExponentialHeightFog->SetFogDensity(LerpedWeather.FogDensity);
	ExponentialHeightFog->SetFogHeightFalloff(LerpedWeather.FogHeightFalloff);
	ExponentialHeightFog->SetFogInscatteringColor(LerpedWeather.FogColor);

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

void AWeatherActor::StartDayCycle(int32 DayLengthMinutes)
{
	if (!HasAuthority() || !ChangingWeatherTimeline || !WeatherDataIsReady)
	{
		UE_LOG(LogStalkerWeather, Error, TEXT("Cannot start day cycle before weather initialization"));
		return;
	}

	// Generate a new forecast at each quarter day, including across midnight.
	const FTimecode Step(6, 0, 0, 0, false);
	const int32 Duration = FMath::Clamp(DayLengthMinutes, 1, 1440) * 60 / 4;
	ChangingWeatherTimeline->SetTimelineFinishedFunc(
		FOnTimelineEventStatic::CreateUObject(this, &AWeatherActor::AddTime, Step, Duration));
	AddTime(Step, Duration);
}

void AWeatherActor::AddTime(FTimecode Time, int SecondsForChange)
{
	int FinalSeconds = CurrentTime + USMPFunctions::TimecodeToSeconds(Time);
	bool ForceNextDay = false;
	if (FinalSeconds >= USMPFunctions::SECONDS_IN_DAY)
	{
		FinalSeconds -= USMPFunctions::SECONDS_IN_DAY;
		ForceNextDay = true;
	}

	SetTimeOfDay(USMPFunctions::SecondsToTimecode(FinalSeconds), SecondsForChange, ForceNextDay);
}

void AWeatherActor::SetTimeOfDay(FTimecode FinalTime, int SecondsForChange, bool ForceNextDay)
{
	if (!HasAuthority() || AllowedWeathers.Num() == 0 || (SecondsForChange > 1 && CurrentWeatherTypes.Num() < 2)
		|| CurrentWeatherTypes.Num() != CurrentWeatherDatas.Num())
	{
		return;
	}

	FString LastWeatherType = NextWeatherType;
	int32 TransitionLength = CurrentWeatherTypes.Num();
	for (int i = 1; i < CurrentWeatherTypes.Num(); i++)
	{
		if (AllowedWeathers.Contains(CurrentWeatherTypes[i]))
		{
			LastWeatherType = CurrentWeatherTypes[i];
			TransitionLength = i + 1;
			break;
		}
	}

	if (!AllowedWeathers.Contains(LastWeatherType))
	{
		LastWeatherType = AllowedWeathers[UKismetMathLibrary::RandomInteger(AllowedWeathers.Num())];
	}

	FGenerateWeatherData GenerateWeatherData;
	if (SecondsForChange > 1)
	{
		// The server decides which keys survive, including any active weather override.
		GenerateWeatherData.TransitionKeys.Append(CurrentWeatherDatas.GetData(), TransitionLength);
		GenerateWeatherData.TransitionTypes.Append(CurrentWeatherTypes.GetData(), TransitionLength);
	}
	GenerateWeatherData.LastWeatherType = LastWeatherType;
	GenerateWeatherData.StartTime = CurrentTime;
	GenerateWeatherData.Seed = FMath::Rand();
	GenerateWeatherData.FinalTime = FinalTime;
	GenerateWeatherData.SecondsForChange = SecondsForChange;
	GenerateWeatherData.ForceNextDay = ForceNextDay;
	GenerateWeatherData.AllowedWeathers = AllowedWeathers;

	Multicast_GenerateWeather(GenerateWeatherData);
}

void AWeatherActor::Multicast_GenerateWeather_Implementation(FGenerateWeatherData GenerateWeatherData)
{
	if (GenerateWeatherData.AllowedWeathers.Num() == 0)
	{
		return;
	}

	if (!IsEverythingReplicated())
	{
		UE_LOG(LogStalkerWeather, Verbose, TEXT("%s deferred forecast until initial replication completes"), *GetName());
		MissedGenerateWeatherRequest = GenerateWeatherData;
		return;
	}

	ValidateAndFixTimecode(GenerateWeatherData.FinalTime);

	CurrentTime = GenerateWeatherData.StartTime;
	WeatherDataIsReady = false;

	ChangingWeatherTimeline->Stop();
	int FinalTimeInSeconds = USMPFunctions::TimecodeToSeconds(GenerateWeatherData.FinalTime);

	FRandomStream RandomStream = FRandomStream(GenerateWeatherData.Seed);

	bool WillBeNextDay = GenerateWeatherData.ForceNextDay || CurrentTime >= FinalTimeInSeconds;

	// Even an instant change needs a nonzero timeline length for initial replication.
	TimelineLength = FMath::Max(1, GenerateWeatherData.SecondsForChange);
	WeatherTimeline::BuildClockCurve(ChangingTimeRichCurve, CurrentTime, FinalTimeInSeconds, TimelineLength, WillBeNextDay);
	if (TimelineLength == 1)
	{
		CurrentWeatherDatas.Empty();
		CurrentWeatherTypes.Empty();

		NextWeatherType = GenerateWeatherData.AllowedWeathers[RandomStream.RandHelper(GenerateWeatherData.AllowedWeathers.Num())];
		CurrentWeatherDatas.Add(FindWeatherData(GenerateWeatherData.FinalTime, NextWeatherType));
		CurrentWeatherTypes.Add(NextWeatherType);
		NextWeatherType = GenerateWeatherData.AllowedWeathers[RandomStream.RandHelper(GenerateWeatherData.AllowedWeathers.Num())];
		CurrentWeatherDatas.Add(FindNextWeatherData(GenerateWeatherData.FinalTime, NextWeatherType));
		CurrentWeatherTypes.Add(NextWeatherType);
	}
	else
	{
		CurrentWeatherDatas = MoveTemp(GenerateWeatherData.TransitionKeys);
		CurrentWeatherTypes = MoveTemp(GenerateWeatherData.TransitionTypes);

		CurrentWeather = CurrentWeatherDatas[CurrentWeatherDatas.Num() - 1];
		CurrentWeatherType = CurrentWeatherTypes[CurrentWeatherTypes.Num() - 1];
		NextWeatherType = GenerateWeatherData.LastWeatherType;
		NextWeather = FindNextWeatherData(CurrentWeather.StartTime, NextWeatherType);
		CurrentWeatherDatas.Add(NextWeather);
		CurrentWeatherTypes.Add(NextWeatherType);

		constexpr int MaxWeatherSteps = 256;
		int WeatherSteps = 0;
		while (WeatherSteps++ < MaxWeatherSteps
			&& (WillBeNextDay || USMPFunctions::TimecodeToSeconds(CurrentWeather.StartTime) <= FinalTimeInSeconds))
		{
			NextWeatherType = CalculateNextWeatherType(RandomStream, GenerateWeatherData.AllowedWeathers);

			NextWeather = FindNextWeatherData(CurrentWeather.StartTime, NextWeatherType);
			CurrentWeatherDatas.Add(NextWeather);
			CurrentWeatherTypes.Add(NextWeatherType);

			if (USMPFunctions::TimecodeToSeconds(NextWeather.StartTime) <= USMPFunctions::TimecodeToSeconds(CurrentWeather.StartTime))
			{
				WillBeNextDay = false;

				if (USMPFunctions::TimecodeToSeconds(CurrentWeather.StartTime) <= FinalTimeInSeconds)
				{
					break;
				}
			}

			CurrentWeather = NextWeather;
		}
	}

	CurrentWeather = CurrentWeatherDatas[0];
	CurrentWeatherType = CurrentWeatherTypes[0];
	NextWeather = CurrentWeatherDatas[1];
	NextWeatherType = CurrentWeatherTypes[1];

	ChangingTimeCurve->FloatCurve = ChangingTimeRichCurve;
	ChangingWeatherTimeline->SetTimelineLength(TimelineLength);

	ValidateAndFixCurrentWeatherDatas();

	WeatherDataIsReady = true;
	TimelinePosition = 0;
	UE_LOG(LogStalkerWeather, Log, TEXT("%s forecast seed=%d clock=%d->%d duration=%ds keys=%d weather=%s->%s"),
		*GetName(), GenerateWeatherData.Seed, GenerateWeatherData.StartTime, FinalTimeInSeconds,
		TimelineLength, CurrentWeatherDatas.Num(), *CurrentWeatherType, *NextWeatherType);
	ChangingWeatherTimeline->SetPlaybackPosition(0, true, true);
	ChangingWeatherTimeline->Play();
}

void AWeatherActor::OverrideWeatherNormal(const TArray<FString> &BetweenWeatherTypes, FTimecode StartTime, const TArray<FTimecode> &BetweenTimes, FTimecode EndTime, bool KeepSunMovement)
{
	FOverrideWeatherNormalData OverrideWeatherNormalData;
	OverrideWeatherNormalData.Seed = FMath::Rand();
	OverrideWeatherNormalData.BetweenWeatherTypes = BetweenWeatherTypes;
	OverrideWeatherNormalData.StartTime = StartTime;
	OverrideWeatherNormalData.BetweenTimes = BetweenTimes;
	OverrideWeatherNormalData.EndTime = EndTime;
	OverrideWeatherNormalData.KeepSunMovement = KeepSunMovement;

	Multicast_OverrideWeatherNormal(OverrideWeatherNormalData);
}

void AWeatherActor::Multicast_OverrideWeatherNormal_Implementation(FOverrideWeatherNormalData OverrideWeatherNormalData)
{
	if (OverrideWeatherNormalData.BetweenTimes.Num() != OverrideWeatherNormalData.BetweenWeatherTypes.Num())
	{
		return;
	}

	TArray<FWeatherTimeOfDayData> BetweenWeathers;
	for (int i = 0; i < OverrideWeatherNormalData.BetweenTimes.Num(); i++)
	{
		const FNormalWeatherTypeData* Data = Weathers.Find(OverrideWeatherNormalData.BetweenWeatherTypes[i]);
		if (!Data || Data->Hours.Num() == 0)
		{
			return;
		}
		FWeatherTimeOfDayData WeatherData = FindWeatherData(OverrideWeatherNormalData.BetweenTimes[i], OverrideWeatherNormalData.BetweenWeatherTypes[i]);
		WeatherData.StartTime = OverrideWeatherNormalData.BetweenTimes[i];
		BetweenWeathers.Add(WeatherData);
	}

	DoOverrideWeather(OverrideWeatherNormalData.Seed, BetweenWeathers, OverrideWeatherNormalData.BetweenWeatherTypes, OverrideWeatherNormalData.StartTime, OverrideWeatherNormalData.EndTime, OverrideWeatherNormalData.KeepSunMovement);
}

void AWeatherActor::OverrideWeatherSpecial(FString WeatherType, FTimecode StartTime, FTimecode StartFullTime, FTimecode EndFullTime, FTimecode EndTime)
{
	FOverrideWeatherSpecialData OverrideWeatherSpecialData;
	OverrideWeatherSpecialData.Seed = FMath::Rand();
	OverrideWeatherSpecialData.WeatherType = WeatherType;
	OverrideWeatherSpecialData.StartTime = StartTime;
	OverrideWeatherSpecialData.StartFullTime = StartFullTime;
	OverrideWeatherSpecialData.EndFullTime = EndFullTime;
	OverrideWeatherSpecialData.EndTime = EndTime;

	Multicast_OverrideWeatherSpecial(OverrideWeatherSpecialData);
}

void AWeatherActor::Multicast_OverrideWeatherSpecial_Implementation(FOverrideWeatherSpecialData OverrideWeatherSpecialData)
{
	FSpecialWeatherTypeData* Special = SpecialWeathers.Find(OverrideWeatherSpecialData.WeatherType);
	if (!Special || Special->Hours.Num() != Special->WeatherTypes.Num())
	{
		UE_LOG(LogStalkerWeather, Warning, TEXT("%s invalid special weather '%s'"), *GetName(), *OverrideWeatherSpecialData.WeatherType);
		return;
	}

	TArray<FWeatherTimeOfDayData> WeathersToInsert = Special->Hours;
	if (!WeatherTimeline::ScaleSpecialWeather(WeathersToInsert, OverrideWeatherSpecialData.StartFullTime, OverrideWeatherSpecialData.EndFullTime))
	{
		UE_LOG(LogStalkerWeather, Warning, TEXT("%s special weather '%s' has no duration"), *GetName(), *OverrideWeatherSpecialData.WeatherType);
		return;
	}

	DoOverrideWeather(OverrideWeatherSpecialData.Seed, WeathersToInsert, Special->WeatherTypes, OverrideWeatherSpecialData.StartTime, OverrideWeatherSpecialData.EndTime, false);
}

void AWeatherActor::DoOverrideWeather(int Seed, TArray<FWeatherTimeOfDayData> &WeathersToInsert, TArray<FString> &WeatherTypesToInsert, FTimecode StartTime, FTimecode EndTime, bool KeepSunMovement)
{
	if (AllowedWeathers.Num() == 0 || CurrentWeatherDatas.Num() < 2 || CurrentWeatherDatas.Num() != CurrentWeatherTypes.Num()
		|| WeathersToInsert.Num() == 0 || WeathersToInsert.Num() != WeatherTypesToInsert.Num())
	{
		return;
	}

	FRandomStream RandomStream = FRandomStream(Seed);

	ValidateAndFixTimecode(StartTime);
	ValidateAndFixTimecode(EndTime);

	for (FWeatherTimeOfDayData& Key : WeathersToInsert)
	{
		ValidateAndFixTimecode(Key.StartTime);
	}

	WeatherTimeline::FOverride Override(CurrentWeatherDatas, CurrentWeatherTypes, StartTime, WeathersToInsert, EndTime);
	auto MakeBoundary = [this, &RandomStream](int32 Index, FTimecode Time, const FString& RequestedType,
		bool bStart, FString& Type)
	{
		if (Index < CurrentWeatherDatas.Num())
		{
			Type = CurrentWeatherTypes[bStart ? Index - 1 : Index];
			return LerpWeather(CurrentWeatherDatas[Index - 1], CurrentWeatherDatas[Index], Time);
		}

		Type = AllowedWeathers.Contains(RequestedType) ? RequestedType : CurrentWeatherTypes.Last();
		if (!AllowedWeathers.Contains(Type))
		{
			Type = AllowedWeathers[RandomStream.RandHelper(AllowedWeathers.Num())];
		}
		FWeatherTimeOfDayData Boundary = FindWeatherData(Time, Type);
		Boundary.StartTime = Time;
		return Boundary;
	};

	FString StartWeatherType;
	const FWeatherTimeOfDayData StartWeather = MakeBoundary(Override.StartIndex, StartTime, WeatherTypesToInsert[0], true, StartWeatherType);
	for (int32 i = 0; i < WeathersToInsert.Num(); ++i)
	{
		const int32 Index = Override.MiddleIndices[i];
		if ((KeepSunMovement || i == 0 || i == WeathersToInsert.Num() - 1) && Index < CurrentWeatherDatas.Num())
		{
			const FWeatherTimeOfDayData Sun = LerpWeather(CurrentWeatherDatas[Index - 1], CurrentWeatherDatas[Index], WeathersToInsert[i].StartTime);
			WeathersToInsert[i].SunLongitude = Sun.SunLongitude;
			WeathersToInsert[i].SunAltitude = Sun.SunAltitude;
		}
	}
	FString EndWeatherType;
	const FWeatherTimeOfDayData EndWeather = MakeBoundary(Override.EndIndex, EndTime, WeatherTypesToInsert.Last(), false, EndWeatherType);

	Override.Insert(Override.StartIndex, StartWeather, StartWeatherType);
	for (int32 i = 0; i < WeathersToInsert.Num(); ++i)
	{
		Override.Insert(Override.MiddleIndices[i], WeathersToInsert[i], WeatherTypesToInsert[i]);
	}
	Override.Insert(Override.EndIndex, EndWeather, EndWeatherType);

	ValidateAndFixCurrentWeatherDatas();

	CurrentWeather = CurrentWeatherDatas[0];
	CurrentWeatherType = CurrentWeatherTypes[0];
	NextWeather = CurrentWeatherDatas[1];
	NextWeatherType = CurrentWeatherTypes[1];
}

FString AWeatherActor::CalculateNextWeatherType(FRandomStream &RandomStream, const TArray<FString> &TheAllowedWeathers)
{
	TArray<FNextPossibleWeather> NextPossibleWeathers = Weathers[NextWeatherType].NextPossibleWeathers
		.FilterByPredicate([&TheAllowedWeathers](const FNextPossibleWeather& NextPossibleWeather)
	{
		return TheAllowedWeathers.Contains(NextPossibleWeather.WeatherType);
	});

	if (NextPossibleWeathers.Num() > 0)
	{
		int TotalWeatherPossibilities = 0;
		for (FNextPossibleWeather NextPossibleWeather : NextPossibleWeathers)
		{
			TotalWeatherPossibilities += NextPossibleWeather.Possibility;
		}
		int NextPossibleWeatherRand = RandomStream.RandRange(0, TotalWeatherPossibilities);
		int PossibilityOffset = 0;
		for (FNextPossibleWeather NextPossibleWeather : NextPossibleWeathers)
		{
			PossibilityOffset += NextPossibleWeather.Possibility;
			if (NextPossibleWeatherRand < PossibilityOffset)
			{
				return NextPossibleWeather.WeatherType;
			}
		}
	}

	TArray<FString> WeatherTypes = TheAllowedWeathers;

	if (WeatherTypes.Num() <= 0)
	{
		Weathers.GetKeys(WeatherTypes);
	}

	return WeatherTypes[RandomStream.RandHelper(WeatherTypes.Num())];
}

void AWeatherActor::Multicast_PauseChangingWeather_Implementation()
{
	ChangingWeatherTimeline->Stop();
}

void AWeatherActor::Multicast_ResumeChangingWeather_Implementation()
{
	ChangingWeatherTimeline->Play();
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

FWeatherTimeOfDayData AWeatherActor::FindWeatherData(FTimecode Time, FString WeatherType)
{
	FWeatherTimeOfDayData WeatherToReturn = Weathers[WeatherType].Hours[0];
	for (FWeatherTimeOfDayData WeatherTimeOfDayData : Weathers[WeatherType].Hours)
	{
		if (USMPFunctions::TimecodeToSeconds(WeatherTimeOfDayData.StartTime) <= USMPFunctions::TimecodeToSeconds(Time)
			&& USMPFunctions::TimecodeToSeconds(WeatherToReturn.StartTime) <= USMPFunctions::TimecodeToSeconds(WeatherTimeOfDayData.StartTime))
		{
			WeatherToReturn = WeatherTimeOfDayData;
		}
	}

	return WeatherToReturn;
}

FWeatherTimeOfDayData AWeatherActor::FindNextWeatherData(FTimecode Time, FString WeatherType)
{
	FWeatherTimeOfDayData WeatherToReturn;
	for (int i = 0; i < Weathers[WeatherType].Hours.Num(); i++)
	{
		if (USMPFunctions::TimecodeToSeconds(Weathers[WeatherType].Hours[i].StartTime) <= USMPFunctions::TimecodeToSeconds(Time))
		{
			if (i == Weathers[WeatherType].Hours.Num() - 1)
			{
				WeatherToReturn = Weathers[WeatherType].Hours[0];
			}
			else
			{
				WeatherToReturn = Weathers[WeatherType].Hours[i + 1];
			}
		}
	}

	return WeatherToReturn;
}

FWeatherTimeOfDayData AWeatherActor::LerpWeather(FWeatherTimeOfDayData& WeatherBefore, FWeatherTimeOfDayData& WeatherAfter, FTimecode Time)
{
	return LerpWeatherF(WeatherBefore, WeatherAfter, USMPFunctions::TimecodeToSeconds(Time));
}

FWeatherTimeOfDayData AWeatherActor::LerpWeatherF(FWeatherTimeOfDayData& WeatherBefore, FWeatherTimeOfDayData& WeatherAfter, float Time)
{
	WeatherLerpValue = CalculateWeatherLerpF(WeatherBefore.StartTime, WeatherAfter.StartTime, Time);

	FWeatherTimeOfDayData ReturnWeather;

	ReturnWeather.StartTime = USMPFunctions::SecondsToTimecode(Time);

	ReturnWeather.SunLongitude = UKismetMathLibrary::Lerp(WeatherBefore.SunLongitude, WeatherAfter.SunLongitude, WeatherLerpValue);
	ReturnWeather.SunAltitude = UKismetMathLibrary::Lerp(WeatherBefore.SunAltitude, WeatherAfter.SunAltitude, WeatherLerpValue);
	ReturnWeather.SunLightColor = UKismetMathLibrary::LinearColorLerp(WeatherBefore.SunLightColor, WeatherAfter.SunLightColor, WeatherLerpValue);
	ReturnWeather.SunLightIntensity = UKismetMathLibrary::Lerp(WeatherBefore.SunLightIntensity, WeatherAfter.SunLightIntensity, WeatherLerpValue);

	if (WeatherLerpValue < 0.5)
	{
		ReturnWeather.SkyCubemap = WeatherBefore.SkyCubemap;
	}
	else
	{
		ReturnWeather.SkyCubemap = WeatherAfter.SkyCubemap;
	}
	ReturnWeather.SkyColor = UKismetMathLibrary::LinearColorLerp(WeatherBefore.SkyColor, WeatherAfter.SkyColor, WeatherLerpValue);
	ReturnWeather.SkyLightColor = UKismetMathLibrary::LinearColorLerp(WeatherBefore.SkyLightColor, WeatherAfter.SkyLightColor, WeatherLerpValue);
	ReturnWeather.SkyLightIntensity = UKismetMathLibrary::Lerp(WeatherBefore.SkyLightIntensity, WeatherAfter.SkyLightIntensity, WeatherLerpValue);

	ReturnWeather.FogColor = UKismetMathLibrary::LinearColorLerp(WeatherBefore.FogColor, WeatherAfter.FogColor, WeatherLerpValue);
	ReturnWeather.FogDensity = UKismetMathLibrary::Lerp(WeatherBefore.FogDensity, WeatherAfter.FogDensity, WeatherLerpValue);
	ReturnWeather.FogHeightFalloff = UKismetMathLibrary::Lerp(WeatherBefore.FogHeightFalloff, WeatherAfter.FogHeightFalloff, WeatherLerpValue);

	ReturnWeather.RainColor = UKismetMathLibrary::LinearColorLerp(WeatherBefore.RainColor, WeatherAfter.RainColor, WeatherLerpValue);
	ReturnWeather.RainIntensity = UKismetMathLibrary::Lerp(WeatherBefore.RainIntensity, WeatherAfter.RainIntensity, WeatherLerpValue);
	ReturnWeather.RainVelocity = UKismetMathLibrary::VLerp(WeatherBefore.RainVelocity, WeatherAfter.RainVelocity, WeatherLerpValue);

	ReturnWeather.Wetness = UKismetMathLibrary::Lerp(WeatherBefore.Wetness, WeatherAfter.Wetness, WeatherLerpValue);
	ReturnWeather.WindIntensity = UKismetMathLibrary::Lerp(WeatherBefore.WindIntensity, WeatherAfter.WindIntensity, WeatherLerpValue);

	return ReturnWeather;
}

float AWeatherActor::CalculateWeatherLerp(FTimecode StartTime, FTimecode EndTime, FTimecode Time)
{
	return CalculateWeatherLerpF(StartTime, EndTime, USMPFunctions::TimecodeToSeconds(Time));
}

float AWeatherActor::CalculateWeatherLerpF(FTimecode StartTime, FTimecode EndTime, float Time)
{
	return WeatherTimeline::Blend(StartTime, EndTime, Time);
}

void AWeatherActor::ValidateAndFixTimecode(FTimecode& Timecode)
{
	while (Timecode.Seconds >= 60)
	{
		Timecode.Minutes += 1;
		Timecode.Seconds -= 60;
	}
	while (Timecode.Minutes >= 60)
	{
		Timecode.Hours += 1;
		Timecode.Minutes -= 60;
	}
	while (Timecode.Hours >= 24)
	{
		Timecode.Hours -= 24;
	}
}

void AWeatherActor::ValidateAndFixCurrentWeatherDatas()
{
	for (FWeatherTimeOfDayData& Weather : CurrentWeatherDatas)
	{
		ValidateAndFixTimecode(Weather.StartTime);
	}
}
