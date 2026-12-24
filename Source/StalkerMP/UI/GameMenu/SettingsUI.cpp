#include "SettingsUI.h"

#include "CommonActivatableWidgetSwitcher.h"
#include "Input/CommonUIInputTypes.h"
#include "InputCoreTypes.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/UI/GameMenu/ControlsSettingsUI.h"
#include "StalkerMP/UI/GameMenu/GeneralSettingsUI.h"
#include "StalkerMP/UI/GameMenu/Settings/SettingRowWidgets.h"
#include "StalkerMP/UI/GameMenu/SoundSettingsUI.h"
#include "StalkerMP/UI/GameMenu/VideoSettingsUI.h"

void USettingsUI::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	bIsBackHandler = true;
	SetIsFocusable(true);

	if (Button_General)
	{
		Button_General->OnClicked().AddUObject(this, &USettingsUI::ShowGeneralSettingsUI);
	}
	if (Button_Video)
	{
		Button_Video->OnClicked().AddUObject(this, &USettingsUI::ShowVideoSettingsUI);
	}
	if (Button_Sound)
	{
		Button_Sound->OnClicked().AddUObject(this, &USettingsUI::ShowSoundSettingsUI);
	}
	if (Button_Controls)
	{
		Button_Controls->OnClicked().AddUObject(this, &USettingsUI::ShowControlsSettingsUI);
	}
	if (Button_Close)
	{
		Button_Close->OnClicked().AddUObject(this, &USettingsUI::CloseSettings);
	}
}

void USettingsUI::NativeConstruct()
{
	Super::NativeConstruct();
	ShowGeneralSettingsUI();
}

TOptional<FUIInputConfig> USettingsUI::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::All, EMouseCaptureMode::NoCapture, false);
}

bool USettingsUI::NativeOnHandleBackAction()
{
	CloseSettings();
	return true;
}

FReply USettingsUI::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape && !InKeyEvent.IsRepeat())
	{
		CloseSettings();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void USettingsUI::SetPlayerController(ABasePlayerController* ThePlayerController)
{
	PlayerController = ThePlayerController;

	USettingsListPanel* Panels[] = { Panel_General, Panel_Video, Panel_Sound, Panel_Controls };
	for (USettingsListPanel* Panel : Panels)
	{
		if (IsValid(Panel))
		{
			Panel->SetPlayerController(ThePlayerController);
		}
	}
}

void USettingsUI::SelectTab(UCommonActivatableWidget* Panel, UStalkerSettingsButton* ActiveButton)
{
	if (Switcher_Tabs && IsValid(Panel))
	{
		Switcher_Tabs->SetActiveWidget(Panel);
	}

	UStalkerSettingsButton* TabButtons[] = { Button_General, Button_Video, Button_Sound, Button_Controls };
	for (UStalkerSettingsButton* Button : TabButtons)
	{
		if (IsValid(Button))
		{
			Button->SetIsSelected(Button == ActiveButton, false);
		}
	}
}

void USettingsUI::ShowGeneralSettingsUI()
{
	SelectTab(Panel_General, Button_General);
}

void USettingsUI::ShowVideoSettingsUI()
{
	SelectTab(Panel_Video, Button_Video);
}

void USettingsUI::ShowSoundSettingsUI()
{
	SelectTab(Panel_Sound, Button_Sound);
}

void USettingsUI::ShowControlsSettingsUI()
{
	SelectTab(Panel_Controls, Button_Controls);
}

void USettingsUI::CloseSettings()
{
	if (IsValid(PlayerController))
	{
		PlayerController->ShowSettingsUI(false);
	}
}
