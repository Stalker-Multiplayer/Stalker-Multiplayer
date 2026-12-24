// Fill out your copyright notice in the Description page of Project Settings.


#include "CrosshairWidget.h"

#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/Settings/StalkerGameUserSettings.h"


void UCrosshairWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
	{
		OnPlayerSettingsChanged(*Settings);
		Settings->OnPlayerSettingsChanged.AddUObject(this, &UCrosshairWidget::OnPlayerSettingsChanged);
	}
}

void UCrosshairWidget::NativeDestruct()
{
	if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
	{
		Settings->OnPlayerSettingsChanged.RemoveAll(this);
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

void UCrosshairWidget::OnPlayerSettingsChanged(const UStalkerGameUserSettings& Settings)
{
	SetLinesGap(Settings.GetCrosshairLinesGap());
	SetLinesSize(Settings.GetCrosshairLinesLength(), Settings.GetCrosshairLinesThickness());
	SetInaccuracyScale(Settings.GetCrosshairInaccuracyScale());
}
