#include "ControlBinding.h"

#include "GameFramework/PlayerInput.h"
#include "StalkerMP/StalkerMPGameInstance.h"

const TArray<FControlBinding>& FControlBinding::All()
{
	// Jump and crouch are also vertical axes for the spectator.
	static const TArray<FControlBinding> Bindings = {
		{ EPlayerAction::MoveForward, StalkerInput::MoveForward, EKeys::W, 1.f, false },
		{ EPlayerAction::MoveBackward, StalkerInput::MoveBackward, EKeys::S, -1.f, false },
		{ EPlayerAction::StrafeLeft, StalkerInput::StrafeLeft, EKeys::A, -1.f, false },
		{ EPlayerAction::StrafeRight, StalkerInput::StrafeRight, EKeys::D, 1.f, false },
		{ EPlayerAction::Jump, StalkerInput::Jump, EKeys::SpaceBar, 1.f },
		{ EPlayerAction::Crouch, StalkerInput::Crouch, EKeys::LeftControl, -1.f },
		{ EPlayerAction::Sprint, StalkerInput::Sprint, EKeys::LeftShift },
		{ EPlayerAction::Walk, StalkerInput::Walk, EKeys::LeftAlt },
		{ EPlayerAction::FirePrimary, StalkerInput::FirePrimary, EKeys::LeftMouseButton },
		{ EPlayerAction::FireSecondary, StalkerInput::FireSecondary, EKeys::RightMouseButton },
		{ EPlayerAction::Reload, StalkerInput::Reload, EKeys::R },
		{ EPlayerAction::SwitchFireMode, StalkerInput::SwitchFireMode, EKeys::B },
		{ EPlayerAction::ToggleInventory, StalkerInput::ToggleInventory, EKeys::Tab },
		{ EPlayerAction::PickWeapon1, StalkerInput::PickWeapon1, EKeys::One },
		{ EPlayerAction::PickWeapon2, StalkerInput::PickWeapon2, EKeys::Two },
		{ EPlayerAction::PickWeapon3, StalkerInput::PickWeapon3, EKeys::Three },
		{ EPlayerAction::UseBandage, StalkerInput::UseBandage, EKeys::Four },
		{ EPlayerAction::UseFirstAidKit, StalkerInput::UseFirstAidKit, EKeys::Five },
		{ EPlayerAction::UseAction, StalkerInput::Action, EKeys::F },
		{ EPlayerAction::ToggleMap, StalkerInput::ToggleMap, EKeys::M },
		{ EPlayerAction::ToggleFlashlight, StalkerInput::ToggleFlashlight, EKeys::L },
		{ EPlayerAction::ThrowBolt, StalkerInput::ThrowBolt, EKeys::Six },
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

void FControlBinding::ApplyAll(UPlayerInput& Input, UStalkerMPGameInstance& Settings)
{
	for (const FControlBinding& Binding : All())
	{
		Binding.Apply(Input, Binding.ReadKey(Settings, false), Binding.ReadKey(Settings, true));
	}
	// Rebuild only this player's cache. Other PIE clients retain their mappings.
	Input.ForceRebuildingKeyMaps(false);
}

void FControlBinding::Apply(UPlayerInput& Input, const FInputChord& Primary, const FInputChord& Secondary) const
{
	if (bBindAction)
	{
		Input.ActionMappings.RemoveAll([this](const FInputActionKeyMapping& Mapping) { return Mapping.ActionName == Name; });
	}
	if (AxisScale != 0.f)
	{
		Input.AxisMappings.RemoveAll([this](const FInputAxisKeyMapping& Mapping) { return Mapping.AxisName == Name; });
	}
	for (const FInputChord& Chord : { Primary, Secondary })
	{
		if (!Chord.Key.IsValid())
		{
			continue;
		}
		if (bBindAction)
		{
			Input.ActionMappings.AddUnique(FInputActionKeyMapping(Name, Chord.Key, Chord.bShift, Chord.bCtrl, Chord.bAlt, Chord.bCmd));
		}
		if (AxisScale != 0.f)
		{
			// Legacy axes have no modifiers. Two chords can share one physical axis key.
			Input.AxisMappings.AddUnique(FInputAxisKeyMapping(Name, Chord.Key, AxisScale));
		}
	}
}
