// Fill out your copyright notice in the Description page of Project Settings.

#include "SettingsUI.h"

#include "StalkerMP/UI/GameMenu/GeneralSettingsUI.h"
#include "StalkerMP/UI/GameMenu/VideoSettingsUI.h"
#include "StalkerMP/UI/GameMenu/SoundSettingsUI.h"
#include "StalkerMP/UI/GameMenu/ControlsSettingsUI.h"
#include "StalkerMP/GameModes/BasePlayerController.h"


void USettingsUI::NativeConstruct()
{
	Super::NativeConstruct();

	ShowGeneralSettingsUI();
}

void USettingsUI::SetPlayerController(ABasePlayerController* ThePlayerController)
{
	Super::SetPlayerController(ThePlayerController);

	UBaseMenuUI* Panels[] = { GetGeneralSettingsUI(), GetVideoSettingsUI(), GetSoundSettingsUI(), GetControlsSettingsUI() };
	for (UBaseMenuUI* Panel : Panels)
	{
		if (IsValid(Panel))
		{
			Panel->SetPlayerController(ThePlayerController);
		}
	}
}

void USettingsUI::HideSubSettings()
{
	UBaseMenuUI* Panels[] = { GetGeneralSettingsUI(), GetVideoSettingsUI(), GetSoundSettingsUI(), GetControlsSettingsUI() };
	for (UBaseMenuUI* Panel : Panels)
	{
		if (IsValid(Panel))
		{
			Panel->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void USettingsUI::ShowGeneralSettingsUI()
{
	HideSubSettings();
	if (UBaseMenuUI* Panel = GetGeneralSettingsUI())
	{
		Panel->SetVisibility(ESlateVisibility::Visible);
	}
}

void USettingsUI::ShowVideoSettingsUI()
{
	HideSubSettings();
	if (UBaseMenuUI* Panel = GetVideoSettingsUI())
	{
		Panel->SetVisibility(ESlateVisibility::Visible);
	}
}

void USettingsUI::ShowSoundSettingsUI()
{
	HideSubSettings();
	if (UBaseMenuUI* Panel = GetSoundSettingsUI())
	{
		Panel->SetVisibility(ESlateVisibility::Visible);
	}
}

void USettingsUI::ShowControlsSettingsUI()
{
	HideSubSettings();
	if (UBaseMenuUI* Panel = GetControlsSettingsUI())
	{
		Panel->SetVisibility(ESlateVisibility::Visible);
	}
}

void USettingsUI::CloseSettings()
{
	if (IsValid(PlayerController))
	{
		PlayerController->ShowSettingsUI(false);
	}
}
