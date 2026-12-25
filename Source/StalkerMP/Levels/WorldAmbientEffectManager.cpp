// Fill out your copyright notice in the Description page of Project Settings.


#include "WorldAmbientEffectManager.h"

#include "StalkerMP/Levels/WeatherActor.h"
#include "StalkerMP/Levels/BaseWorldAmbientEffect.h"

#include "EngineUtils.h"

AWorldAmbientEffectManager::AWorldAmbientEffectManager()
{
	PrimaryActorTick.bCanEverTick = true;

	SetActorTickInterval(1);
	SetTickGroup(ETickingGroup::TG_PostUpdateWork);
	bReplicates = false;
}

void AWorldAmbientEffectManager::BeginPlay()
{
	Super::BeginPlay();

	const ENetMode NetMode = GetNetMode();
	for (TActorIterator<ABaseWorldAmbientEffect> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		ABaseWorldAmbientEffect* Effect = *ActorItr;
		if ((NetMode == NM_DedicatedServer && !Effect->GetIsReplicated())
			|| (NetMode == NM_Client && Effect->GetIsReplicated()))
		{
			continue;
		}

		RegisteredEffects.Add(Effect);
		for (const FString& WeatherType : Effect->RequiredWeathers)
		{
			EffectsMap.FindOrAdd(WeatherType).Effects.Add(Effect);
		}
	}

	if (RegisteredEffects.IsEmpty())
	{
		SetActorTickEnabled(false);
	}
}

void AWorldAmbientEffectManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!IsValid(WeatherActor))
	{
		return;
	}

	const FAmbientEffectsArray* Current = EffectsMap.Find(WeatherActor->GetCurrentWeatherType());
	const FAmbientEffectsArray* Next = EffectsMap.Find(WeatherActor->GetNextWeatherType());
	const int CurrentTime = WeatherActor->GetCurrentTime();
	const float Lerp = WeatherActor->GetWeatherLerpValue();

	for (ABaseWorldAmbientEffect* Effect : RegisteredEffects)
	{
		if (!IsValid(Effect))
		{
			continue;
		}

		const bool bCurrent = Current && Current->Effects.Contains(Effect);
		const bool bNext = Next && Next->Effects.Contains(Effect);
		const bool bInTime = CurrentTime >= Effect->StartTimeInt && CurrentTime <= Effect->EndTimeInt;
		if ((!bCurrent && !bNext) || !bInTime)
		{
			Effect->Update(0, Effect->DefaultFadeTime);
		}
		else if ((bCurrent && bNext) || !Effect->AffectedByWeatherLerp)
		{
			Effect->Update(1, Effect->DefaultFadeTime);
		}
		else
		{
			Effect->Update(bCurrent ? 1.0f - Lerp : Lerp, GetActorTickInterval());
		}
	}
}
