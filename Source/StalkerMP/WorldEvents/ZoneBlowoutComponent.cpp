#include "StalkerMP/WorldEvents/ZoneBlowoutComponent.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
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

		const FString WeatherName = (StartFullTime.Hours >= 6 && StartFullTime.Hours < 18)
			? TEXT("blowout_day")
			: TEXT("blowout_night");

		WeatherActor->OverrideWeatherSpecial(WeatherName, StartTime, StartFullTime, EndFullTime, EndTime);
	}
}

UZoneBlowoutComponent::UZoneBlowoutComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = false;
}

void UZoneBlowoutComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UZoneBlowoutComponent, BlowoutState);
}

void UZoneBlowoutComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearPhaseTimer();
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
	ApplyBlowoutWeatherOverride(GetWorld(), WarningDuration, ActiveDuration, AftermathDuration);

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

	if (BlowoutState.Phase == EZoneBlowoutPhase::Warning)
	{
		ApplyBlowoutWeatherOverride(GetWorld(), WarningDuration, ActiveDuration, AftermathDuration);
	}

	OnPhaseChanged.Broadcast(BlowoutState);
	Owner->ForceNetUpdate();
}

void UZoneBlowoutComponent::OnRep_BlowoutState()
{
	OnPhaseChanged.Broadcast(BlowoutState);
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
		return;
	}

	BlowoutState.PhaseEndServerTime = GetServerWorldTime() + ClampedDuration;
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
