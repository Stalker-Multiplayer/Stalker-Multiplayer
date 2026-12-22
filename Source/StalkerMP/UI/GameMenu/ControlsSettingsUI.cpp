#include "ControlsSettingsUI.h"

#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/Input/ControlBinding.h"
#include "StalkerMP/Settings/PlayerSettings.h"
#include "StalkerMP/StalkerMPGameInstance.h"

#define LOCTEXT_NAMESPACE "ControlsSettings"

FText UControlsSettingsUI::GetActionDisplayName(EPlayerAction Action)
{
	switch (Action)
	{
	case EPlayerAction::MoveForward:      return LOCTEXT("MoveForward", "Move Forward");
	case EPlayerAction::MoveBackward:     return LOCTEXT("MoveBackward", "Move Backward");
	case EPlayerAction::StrafeLeft:       return LOCTEXT("StrafeLeft", "Strafe Left");
	case EPlayerAction::StrafeRight:      return LOCTEXT("StrafeRight", "Strafe Right");
	case EPlayerAction::Jump:             return LOCTEXT("Jump", "Jump / Spectator Up");
	case EPlayerAction::Crouch:           return LOCTEXT("Crouch", "Crouch / Spectator Down");
	case EPlayerAction::Sprint:           return LOCTEXT("Sprint", "Sprint");
	case EPlayerAction::Walk:             return LOCTEXT("Walk", "Walk");
	case EPlayerAction::FirePrimary:      return LOCTEXT("FirePrimary", "Fire / Primary Action");
	case EPlayerAction::FireSecondary:    return LOCTEXT("FireSecondary", "Aim / Secondary Action");
	case EPlayerAction::Reload:           return LOCTEXT("Reload", "Reload");
	case EPlayerAction::SwitchFireMode:   return LOCTEXT("SwitchFireMode", "Switch Fire Mode");
	case EPlayerAction::ToggleInventory:  return LOCTEXT("ToggleInventory", "Toggle Inventory");
	case EPlayerAction::PickWeapon1:      return LOCTEXT("PickWeapon1", "Weapon Slot 1");
	case EPlayerAction::PickWeapon2:      return LOCTEXT("PickWeapon2", "Weapon Slot 2");
	case EPlayerAction::PickWeapon3:      return LOCTEXT("PickWeapon3", "Weapon Slot 3");
	case EPlayerAction::UseBandage:       return LOCTEXT("UseBandage", "Use Bandage");
	case EPlayerAction::UseFirstAidKit:   return LOCTEXT("UseFirstAidKit", "Use First Aid Kit");
	case EPlayerAction::UseAction:        return LOCTEXT("UseAction", "Interact / Use");
	case EPlayerAction::ToggleMap:        return LOCTEXT("ToggleMap", "Toggle Map");
	case EPlayerAction::ToggleFlashlight: return LOCTEXT("ToggleFlashlight", "Toggle Flashlight");
	case EPlayerAction::ThrowBolt:        return LOCTEXT("ThrowBolt", "Throw Bolt");
	default:                              return FText::FromString(TEXT("Unknown Action"));
	}
}

void UControlsSettingsUI::BuildSettingItems()
{
	// Mouse Sensitivity
	AddHeader(LOCTEXT("HeaderMouse", "Mouse Sensitivity"));

	AddScalar(
		LOCTEXT("HorizontalSensitivity", "Horizontal Sensitivity"),
		LOCTEXT("HorizontalSensitivityDesc", "Horizontal mouse look speed. Negative values invert the axis."),
		-5.0f, 5.0f, 0.05f, false, FText::GetEmpty(),
		[this]()
		{
			UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
			return Settings ? StalkerSettings::HorizontalSensitivity.Read(*Settings) : StalkerSettings::HorizontalSensitivity.DefaultValue;
		},
		[this](float Value)
		{
			ApplyFloatSetting(StalkerSettings::HorizontalSensitivity.Group, StalkerSettings::HorizontalSensitivity.Key,
				StalkerSettings::HorizontalSensitivity.Normalize(Value));
		});

	AddScalar(
		LOCTEXT("VerticalSensitivity", "Vertical Sensitivity"),
		LOCTEXT("VerticalSensitivityDesc", "Vertical mouse look speed. Negative values invert the axis."),
		-5.0f, 5.0f, 0.05f, false, FText::GetEmpty(),
		[this]()
		{
			UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
			return Settings ? StalkerSettings::VerticalSensitivity.Read(*Settings) : StalkerSettings::VerticalSensitivity.DefaultValue;
		},
		[this](float Value)
		{
			ApplyFloatSetting(StalkerSettings::VerticalSensitivity.Group, StalkerSettings::VerticalSensitivity.Key,
				StalkerSettings::VerticalSensitivity.Normalize(Value));
		});

	// Key Bindings
	AddHeader(LOCTEXT("HeaderKeyBindings", "Key Bindings"));

	const FText KeybindHint = LOCTEXT("KeybindHint", "Click a slot and press a key. Selecting the currently bound key clears the slot.");
	for (const FControlBinding& Binding : FControlBinding::All())
	{
		const EPlayerAction Action = Binding.Action;
		AddKeybind(
			GetActionDisplayName(Action),
			KeybindHint,
			Action,
			[this, Action](bool bSecondary)
			{
				UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
				const FControlBinding* Found = FControlBinding::All().FindByPredicate(
					[Action](const FControlBinding& Entry) { return Entry.Action == Action; });
				return (Settings && Found) ? Found->ReadKey(*Settings, bSecondary) : FInputChord();
			},
			[this, Action](const FInputChord& Primary, const FInputChord& Secondary)
			{
				UpdateKeyBinding(Action, Primary, Secondary);
			});
	}
}

void UControlsSettingsUI::UpdateKeyBinding(EPlayerAction PlayerAction, FInputChord Primary, FInputChord Secondary)
{
	UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
	const FControlBinding* Binding = FControlBinding::All().FindByPredicate(
		[PlayerAction](const FControlBinding& Entry) { return Entry.Action == PlayerAction; });
	if (!Settings || !Binding)
	{
		return;
	}

	if (Primary == Secondary)
	{
		Secondary = FInputChord();
	}

	Binding->StoreKeys(*Settings, Primary, Secondary);
	if (IsValid(PlayerController))
	{
		PlayerController->ApplyControlBindings();
	}
	Settings->SaveSettings(ESettingsType::Controls);
}

#undef LOCTEXT_NAMESPACE
