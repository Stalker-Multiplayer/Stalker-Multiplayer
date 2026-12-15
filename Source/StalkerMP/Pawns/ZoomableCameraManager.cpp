// Fill out your copyright notice in the Description page of Project Settings.


#include "ZoomableCameraManager.h"

#include "StalkerMP/StalkerMPGameInstance.h"
#include "StalkerMP/Levels/WeatherActor.h"
#include "StalkerMP/Settings/VideoSettings.h"

#include "EngineUtils.h"

void AZoomableCameraManager::BeginPlay()
{
	Super::BeginPlay();

	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>())
	{
		OnIntSettingUpdated(StalkerVideo::FieldOfView.Key, StalkerVideo::FieldOfView.Read(*Settings));
		Settings->OnIntSettingValueUpdatedDelegate.AddUObject(this, &AZoomableCameraManager::OnIntSettingUpdated);
	}

	for (TActorIterator<AWeatherActor> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		AWeatherActor* WeatherActor = *ActorItr;
		WeatherActor->AttachRainToCamera(this);
		break;
	}
}

void AZoomableCameraManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>())
	{
		Settings->OnIntSettingValueUpdatedDelegate.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void AZoomableCameraManager::UpdateCamera(float DeltaTime)
{
	if (GetFOVAngle() != TargetFieldOfView)
	{
		float Diff = GetFOVAngle() - TargetFieldOfView;
		float DiffChange = ZoomSpeed * DeltaTime;
		if (Diff <= DiffChange && Diff >= -DiffChange)
		{
			SetFOV(TargetFieldOfView);
		}
		else if (Diff > 0)
		{
			SetFOV(GetFOVAngle() - DiffChange);
		}
		else if (Diff < 0)
		{
			SetFOV(GetFOVAngle() + DiffChange);
		}
	}

	Super::UpdateCamera(DeltaTime);
}

void AZoomableCameraManager::OnIntSettingUpdated(FString Key, int Value)
{
	if (Key.Equals(StalkerVideo::FieldOfView.Key))
	{
		BaseFieldOfView = FMath::Clamp(Value, 60, 120);
		SetZoomScale(ZoomScale);
	}
}

void AZoomableCameraManager::SetZoomScale(float TheZoomScale)
{
	ZoomScale = TheZoomScale > KINDA_SMALL_NUMBER ? TheZoomScale : 1.0f;
	TargetFieldOfView = BaseFieldOfView / ZoomScale;
}
