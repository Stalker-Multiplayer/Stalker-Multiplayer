#include "ControlsSettingsUI.h"

#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/Input/StalkerInputConfig.h"
#include "StalkerMP/Settings/StalkerGameUserSettings.h"
#include "StalkerMP/StalkerMPGameInstance.h"
#include "UserSettings/EnhancedInputUserSettings.h"

#define LOCTEXT_NAMESPACE "ControlsSettings"

UEnhancedInputUserSettings* UControlsSettingsUI::ResolveInputUserSettings() const
{
	if (IsValid(PlayerController))
	{
		if (UEnhancedInputUserSettings* Settings = PlayerController->GetEnhancedInputUserSettings())
		{
			return Settings;
		}
	}

	if (ULocalPlayer* LocalPlayer = GetOwningLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
		{
			return Subsystem->GetUserSettings();
		}
	}

	return nullptr;
}

void UControlsSettingsUI::BuildSettingItems()
{
	// Mouse Sensitivity
	AddHeader(LOCTEXT("HeaderMouse", "Mouse Sensitivity"));

	AddScalar(
		LOCTEXT("HorizontalSensitivity", "Horizontal Sensitivity"),
		LOCTEXT("HorizontalSensitivityDesc", "Horizontal mouse look speed. Negative values invert the axis."),
		-5.0f, 5.0f, 0.05f, false, FText::GetEmpty(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? Settings->GetHorizontalSensitivity() : 1.0f;
		},
		[](float Value)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetHorizontalSensitivity(Value);
				Settings->ApplyPlayerSettings(true);
			}
		});

	AddScalar(
		LOCTEXT("VerticalSensitivity", "Vertical Sensitivity"),
		LOCTEXT("VerticalSensitivityDesc", "Vertical mouse look speed. Negative values invert the axis."),
		-5.0f, 5.0f, 0.05f, false, FText::GetEmpty(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? Settings->GetVerticalSensitivity() : 1.0f;
		},
		[](float Value)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetVerticalSensitivity(Value);
				Settings->ApplyPlayerSettings(true);
			}
		});

	// Key Bindings
	AddHeader(LOCTEXT("HeaderKeyBindings", "Key Bindings"));

	const FText KeybindHint = LOCTEXT("KeybindHint", "Click a slot and press a key. Selecting the currently bound key clears the slot.");
	for (const FStalkerMappableActionInfo& Info : UStalkerInputConfig::GetOrderedMappableActions())
	{
		const FName MappingName = Info.MappingName;
		const FKey DefaultKey = Info.DefaultKey;
		AddKeybind(
			Info.DisplayName,
			KeybindHint,
			MappingName,
			[this, MappingName, DefaultKey](bool bSecondary)
			{
				if (const UEnhancedInputUserSettings* UserSettings = ResolveInputUserSettings())
				{
					const EPlayerMappableKeySlot Slot = bSecondary ? EPlayerMappableKeySlot::Second : EPlayerMappableKeySlot::First;
					const FKey BoundKey = UStalkerInputConfig::GetBoundKey(*UserSettings, MappingName, Slot);
					return BoundKey.IsValid() ? FInputChord(BoundKey) : FInputChord();
				}
				return bSecondary ? FInputChord() : FInputChord(DefaultKey);
			},
			[this, MappingName](const FInputChord& Primary, const FInputChord& Secondary)
			{
				UpdateKeyBinding(MappingName, Primary, Secondary);
			});
	}

	AddAction(
		LOCTEXT("ResetKeyBindings", "Reset Key Bindings"),
		LOCTEXT("ResetKeyBindingsDesc", "Restore all primary and secondary key bindings to their default values."),
		LOCTEXT("ResetKeyBindingsButton", "Reset to Defaults"),
		[this]()
		{
			ResetKeyBindingsToDefault();
		});
}

void UControlsSettingsUI::UpdateKeyBinding(FName MappingName, FInputChord Primary, FInputChord Secondary)
{
	UEnhancedInputUserSettings* UserSettings = ResolveInputUserSettings();
	if (!UserSettings)
	{
		return;
	}

	const UStalkerMPGameInstance* GameInstance = GetGameInstance<UStalkerMPGameInstance>();
	const bool bSaveToDisk = !GameInstance || !GameInstance->IsUsingCustomSettingsDir();

	UStalkerInputConfig::SetBoundKeys(*UserSettings, MappingName, Primary.Key, Secondary.Key, bSaveToDisk);
}

void UControlsSettingsUI::ResetKeyBindingsToDefault()
{
	UEnhancedInputUserSettings* UserSettings = ResolveInputUserSettings();
	if (!UserSettings)
	{
		return;
	}

	const UStalkerMPGameInstance* GameInstance = GetGameInstance<UStalkerMPGameInstance>();
	const bool bSaveToDisk = !GameInstance || !GameInstance->IsUsingCustomSettingsDir();

	if (UStalkerInputConfig::ResetAllBindingsToDefault(*UserSettings, bSaveToDisk))
	{
		RefreshAllItems();
	}
}

#undef LOCTEXT_NAMESPACE
