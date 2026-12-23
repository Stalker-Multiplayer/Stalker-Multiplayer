// Fill out your copyright notice in the Description page of Project Settings.


#include "WorldAmbientThunder.h"

#include "StalkerMP/Levels/WeatherActor.h"

#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Kismet/KismetMathLibrary.h"
#include "EngineUtils.h"

AWorldAmbientThunder::AWorldAmbientThunder()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetCullDistanceSquared(40000000000.0f);

	DefaultComponent = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultComponent"));
	DefaultComponent->SetMobility(EComponentMobility::Static);
	RootComponent = DefaultComponent;

	AudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("AudioComponent"));
	AudioComponent->bAutoActivate = false;
	AudioComponent->bAllowSpatialization = false;
	AudioComponent->bStopWhenOwnerDestroyed = true;
	AudioComponent->bShouldRemainActiveIfDropped = true;
	AudioComponent->Mobility = EComponentMobility::Static;
	AudioComponent->SetupAttachment(RootComponent);

	LightComponent = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("LightComponent"));
	LightComponent->SetMobility(EComponentMobility::Movable);
	LightComponent->bEnableLightShaftBloom = true;
	LightComponent->Intensity = 0;
	LightComponent->SetLightColor(FLinearColor(0.78f, 0.88f, 1.0f, 1.0f));
	LightComponent->SetVisibility(false);
	LightComponent->BloomScale = 0.05f;
	LightComponent->BloomMaxBrightness = 15;
	LightComponent->bUseRayTracedDistanceFieldShadows = true;
	LightComponent->DistanceFieldShadowDistance = 200000;
	LightComponent->SetupAttachment(RootComponent);
}

void AWorldAmbientThunder::BeginPlay()
{
	Super::BeginPlay();
	SetFlashActive(false);

	for (TActorIterator<AWeatherActor> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		WeatherActor = *ActorItr;
		break;
	}
}

void AWorldAmbientThunder::Update(float NewWeatherLerp, float FadeTime)
{
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	if (NewWeatherLerp <= 0.5f || !IsValid(WeatherActor))
	{
		Timers.ClearTimer(NextThunderTimerHandle);
		Timers.ClearTimer(ThunderTimerHandle);
		SetFlashActive(false);
	}
	else if (HasAuthority() && !Timers.IsTimerActive(NextThunderTimerHandle))
	{
		// Fire the first lightning strike quickly when a storm starts so thunder is immediately noticeable.
		const float InitialDelay = FMath::FRandRange(2.5f, 6.0f);
		Timers.SetTimer(NextThunderTimerHandle, this, &AWorldAmbientThunder::ShowThunder, InitialDelay, false);
	}
}

void AWorldAmbientThunder::SetupNextThunder()
{
	const float MinDelay = FMath::Clamp(MinThunderDelay, 4.0f, 12.0f);
	const float MaxDelay = FMath::Max(MinDelay + 4.0f, FMath::Clamp(MaxThunderDelay, 12.0f, 24.0f));
	const float ThunderDelay = FMath::FRandRange(MinDelay, MaxDelay);
	GetWorld()->GetTimerManager().SetTimer(NextThunderTimerHandle, this, &AWorldAmbientThunder::ShowThunder, ThunderDelay, false);
}

void AWorldAmbientThunder::ShowThunder()
{
	if (!IsValid(WeatherActor))
	{
		return;
	}

	// Always shine downward from the storm sky (negative pitch), never upward from underground.
	const FRotator LightRotator(
		FMath::FRandRange(-72.0f, -28.0f),
		FMath::FRandRange(0.0f, 360.0f),
		0.0f
	);
	const int ThunderSound = ThunderSounds.Num() > 0 ? FMath::RandHelper(ThunderSounds.Num()) : INDEX_NONE;
	SoundDelay = FMath::FRandRange(FMath::Max(0.1f, MinSoundDelay), FMath::Max(0.5f, MaxSoundDelay));

	Multicast_ShowThunder(LightRotator, ThunderSound, SoundDelay);
	SetupNextThunder();
}

void AWorldAmbientThunder::Multicast_ShowThunder_Implementation(FRotator LightRotator, int ThunderSoundIndex, float NewSoundDelay)
{
	if (GetNetMode() == NM_DedicatedServer || !IsValid(WeatherActor))
	{
		return;
	}

	SetFlashActive(false);
	LightComponent->SetWorldRotation(LightRotator);
	AudioComponent->SetSound(ThunderSounds.IsValidIndex(ThunderSoundIndex) ? ThunderSounds[ThunderSoundIndex] : nullptr);
	SoundDelay = NewSoundDelay;
	ShowThunderLight1();
}

void AWorldAmbientThunder::SetFlashActive(bool bActive)
{
	if (bActive && IsValid(WeatherActor))
	{
		LastFogMaxOpacity = WeatherActor->GetFogMaxOpacity();
		WeatherActor->SetFogMaxOpacity(0.9f);
		LightComponent->SetLightColor(FLinearColor(0.78f, 0.88f, 1.0f, 1.0f));
		LightComponent->SetIntensity(35.0f);
		LightComponent->SetVisibility(true);
		bFlashActive = true;
	}
	else
	{
		LightComponent->SetIntensity(0);
		LightComponent->SetVisibility(false);
		if (bFlashActive && IsValid(WeatherActor))
		{
			WeatherActor->SetFogMaxOpacity(LastFogMaxOpacity);
		}
		bFlashActive = false;
	}
}

void AWorldAmbientThunder::ShowThunderLight1()
{
	SetFlashActive(true);
	GetWorld()->GetTimerManager().SetTimer(ThunderTimerHandle, this, &AWorldAmbientThunder::HideThunderLight1, 0.09f, false);
}

void AWorldAmbientThunder::HideThunderLight1()
{
	SetFlashActive(false);
	GetWorld()->GetTimerManager().SetTimer(ThunderTimerHandle, this, &AWorldAmbientThunder::ShowThunderLight2, 0.06f, false);
}

void AWorldAmbientThunder::ShowThunderLight2()
{
	SetFlashActive(true);
	GetWorld()->GetTimerManager().SetTimer(ThunderTimerHandle, this, &AWorldAmbientThunder::HideThunderLight2, 0.14f, false);
}

void AWorldAmbientThunder::HideThunderLight2()
{
	SetFlashActive(false);
	if (SoundDelay > 0)
	{
		GetWorld()->GetTimerManager().SetTimer(ThunderTimerHandle, this, &AWorldAmbientThunder::PlayThunderSound, SoundDelay, false);
	}
	else
	{
		PlayThunderSound();
	}
}

void AWorldAmbientThunder::PlayThunderSound()
{
	if (AudioComponent->Sound)
	{
		AudioComponent->Play();
	}
}
