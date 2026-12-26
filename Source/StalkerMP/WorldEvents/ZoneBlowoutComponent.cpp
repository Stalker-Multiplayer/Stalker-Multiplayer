#include "StalkerMP/WorldEvents/ZoneBlowoutComponent.h"

#include "Components/AudioComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "StalkerMP/Levels/WeatherActor.h"
#include "StalkerMP/SMPFunctions.h"
#include "StalkerMP/StalkerMPGameInstance.h"
#include "TimerManager.h"

namespace
{
	void ApplyBlowoutWeatherOverride(UWorld* World, float WarningDuration, float ActiveDuration, float AftermathDuration)
	{
		if (!World)
		{
			return;
		}

		AWeatherActor* WeatherActor = nullptr;
		for (TActorIterator<AWeatherActor> It(World); It; ++It)
		{
			WeatherActor = *It;
			break;
		}

		if (!IsValid(WeatherActor) || !WeatherActor->IsWeatherReady())
		{
			return;
		}

		UStalkerMPGameInstance* Settings = World->GetGameInstance<UStalkerMPGameInstance>();
		const int32 Minutes = Settings ? Settings->GetIntSettingValue(ESettingsType::Server, TEXT("Zone_DayLengthMinutes"), 240) : 240;
		const double TimeScale = 86400.0 / (FMath::Clamp(Minutes, 1, 1440) * 60.0);

		const int32 NowSec = WeatherActor->GetCurrentTime();
		const int32 StartSec = NowSec + 1;
		const int32 FullStartSec = StartSec + FMath::Max(1, FMath::RoundToInt(WarningDuration * TimeScale));
		const int32 FullEndSec = FullStartSec + FMath::Max(1, FMath::RoundToInt(ActiveDuration * TimeScale));
		const int32 EndSec = FullEndSec + FMath::Max(1, FMath::RoundToInt(AftermathDuration * TimeScale));

		const FTimecode StartTime = USMPFunctions::SecondsToTimecode(StartSec);
		const FTimecode StartFullTime = USMPFunctions::SecondsToTimecode(FullStartSec);
		const FTimecode EndFullTime = USMPFunctions::SecondsToTimecode(FullEndSec);
		const FTimecode EndTime = USMPFunctions::SecondsToTimecode(EndSec);

		// Single time-of-day-agnostic blowout modifier over the active day/night cycle.
		WeatherActor->OverrideWeatherSpecial(TEXT("blowout"), StartTime, StartFullTime, EndFullTime, EndTime);
	}
}

UZoneBlowoutComponent::UZoneBlowoutComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = false;

	WarningPhaseSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Audio/Zone/Anomalies/emi_idle.emi_idle")));
	ActivePhaseSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Audio/Zone/Anomalies/blowout.blowout")));
	AftermathPhaseSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Audio/Zone/Anomalies/emi_blowout.emi_blowout")));
}

void UZoneBlowoutComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UZoneBlowoutComponent, BlowoutState, Params);
}

void UZoneBlowoutComponent::BeginPlay()
{
	Super::BeginPlay();
	PreloadPhaseSounds();
}

void UZoneBlowoutComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AudioLoadHandle.IsValid())
	{
		AudioLoadHandle->CancelHandle();
		AudioLoadHandle.Reset();
	}
	CachedWarningSound = nullptr;
	CachedActiveSound = nullptr;
	CachedAftermathSound = nullptr;
	ClearPhaseTimer();
	StopPhaseAudio(0.f);
	Super::EndPlay(EndPlayReason);
}

float UZoneBlowoutComponent::GetRemainingPhaseTime() const
{
	const float ServerTime = GetServerWorldTime();
	return FMath::Max(0.f, BlowoutState.PhaseEndServerTime - ServerTime);
}

void UZoneBlowoutComponent::StartCycle(float InCalmDuration, float InWarningDuration, float InActiveDuration, float InAftermathDuration)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return;
	}

	CalmDuration = FMath::Max(0.f, InCalmDuration);
	WarningDuration = FMath::Max(0.f, InWarningDuration);
	ActiveDuration = FMath::Max(0.f, InActiveDuration);
	AftermathDuration = FMath::Max(0.f, InAftermathDuration);
	bAutoCycleEnabled = true;

	ScheduleNextPhase(GetPhaseDuration(BlowoutState.Phase));
	Owner->ForceNetUpdate();
}

void UZoneBlowoutComponent::StopCycle()
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return;
	}

	bAutoCycleEnabled = false;
	ClearPhaseTimer();
	BlowoutState.PhaseEndServerTime = 0.f;
	MARK_PROPERTY_DIRTY_FROM_NAME(UZoneBlowoutComponent, BlowoutState, this);
	Owner->ForceNetUpdate();
}

void UZoneBlowoutComponent::TriggerBlowoutNow()
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return;
	}

	if (BlowoutState.Phase != EZoneBlowoutPhase::Calm && BlowoutState.Phase != EZoneBlowoutPhase::Aftermath)
	{
		return;
	}

	++BlowoutState.EventNumber;
	BlowoutState.Phase = EZoneBlowoutPhase::Warning;
	ScheduleNextPhase(WarningDuration);
	MARK_PROPERTY_DIRTY_FROM_NAME(UZoneBlowoutComponent, BlowoutState, this);
	ApplyBlowoutWeatherOverride(GetWorld(), WarningDuration, ActiveDuration, AftermathDuration);

	UpdatePhaseAudio();
	OnPhaseChanged.Broadcast(BlowoutState);
	Owner->ForceNetUpdate();
}

void UZoneBlowoutComponent::AdvancePhaseNow()
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return;
	}

	switch (BlowoutState.Phase)
	{
	case EZoneBlowoutPhase::Calm:
		++BlowoutState.EventNumber;
		BlowoutState.Phase = EZoneBlowoutPhase::Warning;
		break;
	case EZoneBlowoutPhase::Warning:
		BlowoutState.Phase = EZoneBlowoutPhase::Active;
		break;
	case EZoneBlowoutPhase::Active:
		BlowoutState.Phase = EZoneBlowoutPhase::Aftermath;
		break;
	case EZoneBlowoutPhase::Aftermath:
		BlowoutState.Phase = EZoneBlowoutPhase::Calm;
		break;
	}

	if (bAutoCycleEnabled || BlowoutState.Phase != EZoneBlowoutPhase::Calm)
	{
		ScheduleNextPhase(GetPhaseDuration(BlowoutState.Phase));
	}
	else
	{
		ClearPhaseTimer();
		BlowoutState.PhaseEndServerTime = 0.f;
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(UZoneBlowoutComponent, BlowoutState, this);

	if (BlowoutState.Phase == EZoneBlowoutPhase::Warning)
	{
		ApplyBlowoutWeatherOverride(GetWorld(), WarningDuration, ActiveDuration, AftermathDuration);
	}

	UpdatePhaseAudio();
	OnPhaseChanged.Broadcast(BlowoutState);
	Owner->ForceNetUpdate();
}

void UZoneBlowoutComponent::OnRep_BlowoutState()
{
	UpdatePhaseAudio();
	OnPhaseChanged.Broadcast(BlowoutState);
}

void UZoneBlowoutComponent::PreloadPhaseSounds()
{
	if (IsRunningDedicatedServer() || !UAssetManager::IsInitialized())
	{
		return;
	}

	TArray<FSoftObjectPath> SoundPaths;
	if (!WarningPhaseSound.IsNull())
	{
		SoundPaths.AddUnique(WarningPhaseSound.ToSoftObjectPath());
	}
	if (!ActivePhaseSound.IsNull())
	{
		SoundPaths.AddUnique(ActivePhaseSound.ToSoftObjectPath());
	}
	if (!AftermathPhaseSound.IsNull())
	{
		SoundPaths.AddUnique(AftermathPhaseSound.ToSoftObjectPath());
	}

	if (SoundPaths.IsEmpty())
	{
		return;
	}

	TWeakObjectPtr<UZoneBlowoutComponent> WeakThis(this);
	AudioLoadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(
		SoundPaths,
		FStreamableDelegate::CreateLambda([WeakThis]()
		{
			if (UZoneBlowoutComponent* Self = WeakThis.Get())
			{
				Self->CachedWarningSound = Self->WarningPhaseSound.Get();
				Self->CachedActiveSound = Self->ActivePhaseSound.Get();
				Self->CachedAftermathSound = Self->AftermathPhaseSound.Get();
			}
		}));
}

void UZoneBlowoutComponent::UpdatePhaseAudio()
{
	if (IsRunningDedicatedServer() || BlowoutState.Phase == LastAudioPhase)
	{
		return;
	}

	LastAudioPhase = BlowoutState.Phase;
	StopPhaseAudio(1.0f);

	TSoftObjectPtr<USoundBase> SoundToPlay;
	TObjectPtr<USoundBase>* CachedSoundSlot = nullptr;
	switch (BlowoutState.Phase)
	{
	case EZoneBlowoutPhase::Warning:
		SoundToPlay = WarningPhaseSound;
		CachedSoundSlot = &CachedWarningSound;
		break;
	case EZoneBlowoutPhase::Active:
		SoundToPlay = ActivePhaseSound;
		CachedSoundSlot = &CachedActiveSound;
		break;
	case EZoneBlowoutPhase::Aftermath:
		SoundToPlay = AftermathPhaseSound;
		CachedSoundSlot = &CachedAftermathSound;
		break;
	default:
		return;
	}

	if (SoundToPlay.IsNull())
	{
		return;
	}

	USoundBase* LoadedSound = CachedSoundSlot ? CachedSoundSlot->Get() : nullptr;
	if (!LoadedSound)
	{
		LoadedSound = SoundToPlay.Get();
	}
	if (!LoadedSound)
	{
		LoadedSound = SoundToPlay.LoadSynchronous();
	}

	if (LoadedSound)
	{
		if (CachedSoundSlot)
		{
			*CachedSoundSlot = LoadedSound;
		}
		ActiveAudioComponent = UGameplayStatics::SpawnSound2D(this, LoadedSound, 0.75f);
	}
}

void UZoneBlowoutComponent::StopPhaseAudio(float FadeOutDuration)
{
	if (UAudioComponent* Audio = ActiveAudioComponent.Get())
	{
		if (FadeOutDuration > 0.f)
		{
			Audio->FadeOut(FadeOutDuration, 0.f);
		}
		else
		{
			Audio->Stop();
		}
	}
	ActiveAudioComponent.Reset();
}

float UZoneBlowoutComponent::GetServerWorldTime() const
{
	if (const UWorld* World = GetWorld())
	{
		if (const AGameStateBase* GameState = World->GetGameState())
		{
			return static_cast<float>(GameState->GetServerWorldTimeSeconds());
		}
		return World->GetTimeSeconds();
	}
	return 0.f;
}

float UZoneBlowoutComponent::GetPhaseDuration(EZoneBlowoutPhase Phase) const
{
	switch (Phase)
	{
	case EZoneBlowoutPhase::Calm:
		return CalmDuration;
	case EZoneBlowoutPhase::Warning:
		return WarningDuration;
	case EZoneBlowoutPhase::Active:
		return ActiveDuration;
	case EZoneBlowoutPhase::Aftermath:
		return AftermathDuration;
	default:
		return 0.f;
	}
}

void UZoneBlowoutComponent::ScheduleNextPhase(float Duration)
{
	ClearPhaseTimer();

	const float ClampedDuration = FMath::Max(0.f, Duration);
	if (ClampedDuration <= 0.f)
	{
		BlowoutState.PhaseEndServerTime = 0.f;
		MARK_PROPERTY_DIRTY_FROM_NAME(UZoneBlowoutComponent, BlowoutState, this);
		return;
	}

	BlowoutState.PhaseEndServerTime = GetServerWorldTime() + ClampedDuration;
	MARK_PROPERTY_DIRTY_FROM_NAME(UZoneBlowoutComponent, BlowoutState, this);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			PhaseTimerHandle,
			this,
			&UZoneBlowoutComponent::AdvancePhaseNow,
			ClampedDuration,
			false);
	}
}

void UZoneBlowoutComponent::ClearPhaseTimer()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PhaseTimerHandle);
	}
}
