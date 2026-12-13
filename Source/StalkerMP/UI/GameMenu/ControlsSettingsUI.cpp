// Fill out your copyright notice in the Description page of Project Settings.

#include "ControlsSettingsUI.h"

#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/Input/ControlBinding.h"
#include "StalkerMP/StalkerMPGameInstance.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/InputKeySelector.h"
#include "Components/ScrollBox.h"
#include "GameFramework/InputSettings.h"
#include "Templates/UnrealTemplate.h"


void UControlsSettingsUI::NativeConstruct()
{
	TGuardValue<bool> Initializing(bIsInitializing, true);
	TGuardValue<bool> SettingKeys(IsBusySettingKeys, true);
	Super::NativeConstruct();

	UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
	if (!Settings)
	{
		return;
	}

	SetHorizontalSensitivity(Settings->GetFloatSettingValue(
		ESettingsType::Controls,
		ABasePlayerController::HORIZONTAL_SENSITIVITY_SETTING_KEY,
		ABasePlayerController::DEFAULT_HORIZONTAL_SENSITIVITY));
	SetVerticalSensitivity(Settings->GetFloatSettingValue(
		ESettingsType::Controls,
		ABasePlayerController::VERTICAL_SENSITIVITY_SETTING_KEY,
		ABasePlayerController::DEFAULT_VERTICAL_SENSITIVITY));

	AddFlashlightRow();
	for (const FControlBinding& Binding : FControlBinding::All())
	{
		const FInputChord Primary = Binding.ReadKey(*Settings, false);
		const FInputChord Secondary = Binding.ReadKey(*Settings, true);
		SetKeyBinding(*Settings, Binding, Primary, Secondary);
	}

	// Rebuild the controller's mappings once, without flushing Input.ini.
	UInputSettings::GetInputSettings()->ForceRebuildKeymaps();
}

void UControlsSettingsUI::AddFlashlightRow()
{
	if (FlashlightPrimary || !ensure(ScrollBox_0))
	{
		return;
	}

	UHorizontalBox* Row = AddSettingsRow(ScrollBox_0, NSLOCTEXT("ControlsSettings", "ToggleFlashlight", "Toggle flashlight"), 0.3f);
	FlashlightPrimary = WidgetTree->ConstructWidget<UInputKeySelector>(UInputKeySelector::StaticClass());
	FlashlightSecondary = WidgetTree->ConstructWidget<UInputKeySelector>(UInputKeySelector::StaticClass());
	for (UInputKeySelector* Selector : { FlashlightPrimary, FlashlightSecondary })
	{
		Selector->SetNoKeySpecifiedText(FText::GetEmpty());
		AddSettingsColumn(Row, Selector, 0.35f, FMargin(16.f));
	}
	FlashlightPrimary->OnKeySelected.AddDynamic(this, &UControlsSettingsUI::OnFlashlightPrimarySelected);
	FlashlightSecondary->OnKeySelected.AddDynamic(this, &UControlsSettingsUI::OnFlashlightSecondarySelected);
}

// As in the Blueprint's CalculateSelectedKeys, selecting the same chord clears it.
void UControlsSettingsUI::OnFlashlightPrimarySelected(FInputChord SelectedKey)
{
	UpdateKeyBinding(EPlayerAction::ToggleFlashlight,
		SelectedKey == FlashlightPrimaryKey ? FInputChord() : SelectedKey, FlashlightSecondaryKey);
}

void UControlsSettingsUI::OnFlashlightSecondarySelected(FInputChord SelectedKey)
{
	UpdateKeyBinding(EPlayerAction::ToggleFlashlight,
		FlashlightPrimaryKey, SelectedKey == FlashlightSecondaryKey ? FInputChord() : SelectedKey);
}

void UControlsSettingsUI::SetHorizontalSensitivity(float Sensitivity)
{
	OnHorizontalSensitivityUpdated(Sensitivity);

	ApplyFloatSetting(ESettingsType::Controls, ABasePlayerController::HORIZONTAL_SENSITIVITY_SETTING_KEY, Sensitivity);
}

void UControlsSettingsUI::SetVerticalSensitivity(float Sensitivity)
{
	OnVerticalSensitivityUpdated(Sensitivity);

	ApplyFloatSetting(ESettingsType::Controls, ABasePlayerController::VERTICAL_SENSITIVITY_SETTING_KEY, Sensitivity);
}

void UControlsSettingsUI::SetKeyBinding(UStalkerMPGameInstance& Settings, const FControlBinding& Binding,
	FInputChord Primary, FInputChord Secondary)
{
	if (Primary.Key == Secondary.Key)
	{
		Secondary = FInputChord();
	}

	UInputSettings* Input = UInputSettings::GetInputSettings();
	Binding.Apply(*Input, Primary, Secondary);
	Binding.StoreKeys(Settings, Primary, Secondary);
	if (!bIsInitializing)
	{
		Input->ForceRebuildKeymaps();
		Input->SaveKeyMappings();
		Settings.SaveSettings(ESettingsType::Controls);
	}

	// The Blueprint only knows about the selectors it owns.
	if (Binding.Action == EPlayerAction::ToggleFlashlight)
	{
		FlashlightPrimaryKey = Primary;
		FlashlightSecondaryKey = Secondary;
		if (FlashlightPrimary && FlashlightSecondary)
		{
			FlashlightPrimary->SetSelectedKey(Primary);
			FlashlightSecondary->SetSelectedKey(Secondary);
		}
	}
	else
	{
		OnKeySet(Binding.Action, Primary, Secondary);
	}
}

void UControlsSettingsUI::UpdateKeyBinding(EPlayerAction PlayerAction, FInputChord InputChord_primary, FInputChord InputChord_secondary)
{
	if (IsBusySettingKeys || !IsValid(PlayerController))
	{
		return;
	}

	UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
	const FControlBinding* Binding = FControlBinding::All().FindByPredicate(
		[PlayerAction](const FControlBinding& Entry) { return Entry.Action == PlayerAction; });
	if (Settings && Binding)
	{
		TGuardValue<bool> SettingKeys(IsBusySettingKeys, true);
		SetKeyBinding(*Settings, *Binding, InputChord_primary, InputChord_secondary);
	}
}
