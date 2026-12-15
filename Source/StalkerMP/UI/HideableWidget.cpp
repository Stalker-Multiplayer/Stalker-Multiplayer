// Fill out your copyright notice in the Description page of Project Settings.


#include "HideableWidget.h"
#include "StalkerMP/Settings/PlayerSettings.h"

#include "StalkerMP/StalkerMPGameInstance.h"

void UHideableWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
	if (!Settings)
	{
		return;
	}

	Settings->OnIntSettingValueUpdatedDelegate.AddUObject(this, &UHideableWidget::OnIntSettingUpdated);

	OnIntSettingUpdated(
		StalkerSettings::HideUIKey,
		StalkerSettings::IsUIHidden(*Settings));
}

void UHideableWidget::NativeDestruct()
{
	if (UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>())
	{
		Settings->OnIntSettingValueUpdatedDelegate.RemoveAll(this);
	}
	Super::NativeDestruct();
}

void UHideableWidget::OnIntSettingUpdated(FString Key, int Value)
{
	if (Key.Equals(StalkerSettings::HideUIKey))
	{
		if (Value > 0)
		{
			Hide();
		}
		else
		{
			Show();
		}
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
