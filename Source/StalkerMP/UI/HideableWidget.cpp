// Fill out your copyright notice in the Description page of Project Settings.


#include "HideableWidget.h"

#include "StalkerMP/Settings/StalkerGameUserSettings.h"

void UHideableWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
	{
		Settings->OnPlayerSettingsChanged.AddUObject(this, &UHideableWidget::OnPlayerSettingsChanged);
		OnPlayerSettingsChanged(*Settings);
	}
}

void UHideableWidget::NativeDestruct()
{
	if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
	{
		Settings->OnPlayerSettingsChanged.RemoveAll(this);
	}
	Super::NativeDestruct();
}

void UHideableWidget::OnPlayerSettingsChanged(const UStalkerGameUserSettings& Settings)
{
	if (Settings.GetHideUI())
	{
		Hide();
	}
	else
	{
		Show();
	}
}

void UHideableWidget::SetVisibility(ESlateVisibility InVisibility)
{
	ActualVisibility = InVisibility;

	if (IsHidden)
	{
		Super::SetVisibility(ESlateVisibility::Collapsed);
	}
	else
	{
		Super::SetVisibility(ActualVisibility);
	}
}

void UHideableWidget::Hide()
{
	IsHidden = true;
	Super::SetVisibility(ESlateVisibility::Collapsed);
}

void UHideableWidget::Show()
{
	IsHidden = false;
	Super::SetVisibility(ActualVisibility);
}
