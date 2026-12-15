// Fill out your copyright notice in the Description page of Project Settings.


#include "CrosshairWidget.h"
#include "StalkerMP/Settings/PlayerSettings.h"

#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/StalkerMPGameInstance.h"


void UCrosshairWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
	if (!Settings)
	{
		return;
	}

	SetLinesGap(StalkerSettings::CrosshairLinesGap.Read(*Settings));

	SetLinesSize(
		StalkerSettings::CrosshairLinesLength.Read(*Settings),
		StalkerSettings::CrosshairLinesThickness.Read(*Settings));

	SetInaccuracyScale(StalkerSettings::CrosshairInaccuracyScale.Read(*Settings));

	Settings->OnFloatSettingValueUpdatedDelegate.AddUObject(this, &UCrosshairWidget::OnFloatSettingUpdated);
}

void UCrosshairWidget::NativeDestruct()
{
	if (UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>())
	{
		Settings->OnFloatSettingValueUpdatedDelegate.RemoveAll(this);
	}
	Super::NativeDestruct();
}

float UCrosshairWidget::GetInaccuracy()
{
	if (PlayerCharacter)
	{
		return LinesGap + PlayerCharacter->GetWeaponInaccuracyRad() * InacuracyScale * INACCURACY_SCALE;
	}
	else
	{
		return 0;
	}
}

EMovingMode UCrosshairWidget::GetMovingMode()
{
	if (PlayerCharacter)
	{
		return PlayerCharacter->GetMovingMode();
	}
	else
	{
		return EMovingMode::Running;
	}
}

void UCrosshairWidget::SetLinesGap(float TheLinesGap)
{
	LinesGap = TheLinesGap;
}

void UCrosshairWidget::SetLinesSize(float Length, float Thickness)
{
	LinesLength = Length;
	LinesThickness = Thickness;
	OnLinesSizeUpdated(LinesLength, LinesThickness);
}

void UCrosshairWidget::SetInaccuracyScale(float TheInacuracyScale)
{
	InacuracyScale = TheInacuracyScale;
}

void UCrosshairWidget::OnFloatSettingUpdated(FString Key, float Value)
{
	if (Key.Equals(StalkerSettings::CrosshairLinesGap.Key))
	{
		SetLinesGap(Value);
	}
	else if (Key.Equals(StalkerSettings::CrosshairLinesLength.Key))
	{
		SetLinesSize(Value, LinesThickness);
	}
	else if (Key.Equals(StalkerSettings::CrosshairLinesThickness.Key))
	{
		SetLinesSize(LinesLength, Value);
	}
	else if (Key.Equals(StalkerSettings::CrosshairInaccuracyScale.Key))
	{
		SetInaccuracyScale(Value);
	}
}
