#include "ControlBinding.h"

#include "GameFramework/InputSettings.h"
#include "GameFramework/PlayerInput.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/StalkerMPGameInstance.h"

const TArray<FControlBinding>& FControlBinding::All()
{
	using PC = ABasePlayerController;
	// Jump and crouch are also vertical axes for the spectator.
	static const TArray<FControlBinding> Bindings = {
		{ EPlayerAction::MoveForward, PC::ACTION_MOVE_FORWARD, EKeys::W, 1.f, false },
		{ EPlayerAction::MoveBackward, PC::ACTION_MOVE_BACKWARD, EKeys::S, -1.f, false },
		{ EPlayerAction::StrafeLeft, PC::ACTION_STRAFE_LEFT, EKeys::A, -1.f, false },
		{ EPlayerAction::StrafeRight, PC::ACTION_STRAFE_RIGHT, EKeys::D, 1.f, false },
		{ EPlayerAction::Jump, PC::ACTION_JUMP, EKeys::SpaceBar, 1.f },
		{ EPlayerAction::Crouch, PC::ACTION_CROUCH, EKeys::LeftControl, -1.f },
		{ EPlayerAction::Sprint, PC::ACTION_SPRINT, EKeys::LeftShift },
		{ EPlayerAction::Walk, PC::ACTION_WALK, EKeys::LeftAlt },
		{ EPlayerAction::FirePrimary, PC::ACTION_FIRE_PRIMARY, EKeys::LeftMouseButton },
		{ EPlayerAction::FireSecondary, PC::ACTION_FIRE_SECONDARY, EKeys::RightMouseButton },
		{ EPlayerAction::Reload, PC::ACTION_RELOAD, EKeys::R },
		{ EPlayerAction::SwitchFireMode, PC::ACTION_SWITCH_FIRE_MODE, EKeys::B },
		{ EPlayerAction::ToggleInventory, PC::ACTION_TOGGLE_INVENTORY, EKeys::Tab },
		{ EPlayerAction::PickWeapon1, PC::ACTION_PICK_WEAPON_1, EKeys::One },
		{ EPlayerAction::PickWeapon2, PC::ACTION_PICK_WEAPON_2, EKeys::Two },
		{ EPlayerAction::PickWeapon3, PC::ACTION_PICK_WEAPON_3, EKeys::Three },
		{ EPlayerAction::UseBandage, PC::ACTION_USE_BANDAGE, EKeys::Four },
		{ EPlayerAction::UseFirstAidKit, PC::ACTION_USE_FIRST_AID_KIT, EKeys::Five },
		{ EPlayerAction::UseAction, PC::ACTION_ACTION, EKeys::F },
		{ EPlayerAction::ToggleMap, PC::ACTION_TOGGLE_MAP, EKeys::M },
		{ EPlayerAction::ToggleFlashlight, PC::ACTION_TOGGLE_FLASHLIGHT, EKeys::L },
	};
	return Bindings;
}

namespace
{
	FString FormatChord(const FInputChord& Chord)
	{
		return FString::Printf(TEXT("%s,%s,%s,%s,%s"), *Chord.Key.GetFName().ToString(),
			Chord.bShift ? TEXT("True") : TEXT("False"), Chord.bCtrl ? TEXT("True") : TEXT("False"),
			Chord.bAlt ? TEXT("True") : TEXT("False"), Chord.bCmd ? TEXT("True") : TEXT("False"));
	}
}

FInputChord FControlBinding::ReadKey(UStalkerMPGameInstance& Settings, bool bSecondary) const
{
	const FString Key = bSecondary ? Name.ToString() + TEXT("Secondary") : Name.ToString();
	const FInputChord Default = bSecondary ? FInputChord() : FInputChord(DefaultKey);
	const FString Value = Settings.GetStringSettingValue(ESettingsType::Controls, Key, FormatChord(Default));
	TArray<FString> Fields;
	if (Value.ParseIntoArray(Fields, TEXT(","), false) != 5)
	{
		return Default;
	}
	return FInputChord(FKey(*Fields[0]), Fields[1].ToBool(), Fields[2].ToBool(), Fields[3].ToBool(), Fields[4].ToBool());
}

void FControlBinding::StoreKeys(UStalkerMPGameInstance& Settings, const FInputChord& Primary, const FInputChord& Secondary) const
{
	Settings.PutStringSettingValue(ESettingsType::Controls, Name.ToString(), FormatChord(Primary));
	Settings.PutStringSettingValue(ESettingsType::Controls, Name.ToString() + TEXT("Secondary"), FormatChord(Secondary));
}

void FControlBinding::Apply(UInputSettings& Input, const FInputChord& Primary, const FInputChord& Secondary) const
{
	// The caller rebuilds keymaps once after the whole batch, including when both keys were cleared.
	if (bBindAction)
	{
		TArray<FInputActionKeyMapping> Existing;
		Input.GetActionMappingByName(Name, Existing);
		for (const auto& Mapping : Existing)
		{
			Input.RemoveActionMapping(Mapping, false);
		}
	}
	if (AxisScale != 0.f)
	{
		TArray<FInputAxisKeyMapping> Existing;
		Input.GetAxisMappingByName(Name, Existing);
		for (const auto& Mapping : Existing)
		{
			Input.RemoveAxisMapping(Mapping, false);
		}
	}
	for (const FInputChord& Chord : { Primary, Secondary })
	{
		if (Chord.Key == EKeys::Invalid)
		{
			continue;
		}
		if (bBindAction)
		{
			Input.AddActionMapping(FInputActionKeyMapping(Name, Chord.Key, Chord.bShift, Chord.bCtrl, Chord.bAlt, Chord.bCmd), false);
		}
		if (AxisScale != 0.f)
		{
			Input.AddAxisMapping(FInputAxisKeyMapping(Name, Chord.Key, AxisScale), false);
		}
	}
}
