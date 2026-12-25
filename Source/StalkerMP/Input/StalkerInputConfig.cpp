#include "StalkerInputConfig.h"

#include "InputAction.h"
#include "InputMappingContext.h"
#include "StalkerMP/StalkerMP.h"
#include "StalkerMP/StalkerMPGameInstance.h"

#define LOCTEXT_NAMESPACE "StalkerInputConfig"

const UStalkerInputConfig* UStalkerInputConfig::Get()
{
	static TWeakObjectPtr<const UStalkerInputConfig> CachedConfig;
	if (!CachedConfig.IsValid())
	{
		CachedConfig = LoadObject<UStalkerInputConfig>(nullptr, DefaultAssetPath);
	}
	return CachedConfig.Get();
}

const TArray<FStalkerMappableActionInfo>& UStalkerInputConfig::GetOrderedMappableActions()
{
	static const TArray<FStalkerMappableActionInfo> Actions = {
		{ StalkerInputMappingNames::MoveForward,      LOCTEXT("MoveForward", "Move Forward"),               LOCTEXT("CatMovement", "Movement"),   EKeys::W },
		{ StalkerInputMappingNames::MoveBackward,     LOCTEXT("MoveBackward", "Move Backward"),             LOCTEXT("CatMovement", "Movement"),   EKeys::S },
		{ StalkerInputMappingNames::StrafeLeft,       LOCTEXT("StrafeLeft", "Strafe Left"),                 LOCTEXT("CatMovement", "Movement"),   EKeys::A },
		{ StalkerInputMappingNames::StrafeRight,      LOCTEXT("StrafeRight", "Strafe Right"),               LOCTEXT("CatMovement", "Movement"),   EKeys::D },
		{ StalkerInputMappingNames::Jump,             LOCTEXT("Jump", "Jump / Spectator Up"),               LOCTEXT("CatMovement", "Movement"),   EKeys::SpaceBar },
		{ StalkerInputMappingNames::Crouch,           LOCTEXT("Crouch", "Crouch / Spectator Down"),         LOCTEXT("CatMovement", "Movement"),   EKeys::LeftControl },
		{ StalkerInputMappingNames::Sprint,           LOCTEXT("Sprint", "Sprint"),                          LOCTEXT("CatMovement", "Movement"),   EKeys::LeftShift },
		{ StalkerInputMappingNames::Walk,             LOCTEXT("Walk", "Walk"),                              LOCTEXT("CatMovement", "Movement"),   EKeys::LeftAlt },
		{ StalkerInputMappingNames::FirePrimary,      LOCTEXT("FirePrimary", "Fire / Primary Action"),      LOCTEXT("CatCombat", "Combat"),       EKeys::LeftMouseButton },
		{ StalkerInputMappingNames::FireSecondary,    LOCTEXT("FireSecondary", "Aim / Secondary Action"),   LOCTEXT("CatCombat", "Combat"),       EKeys::RightMouseButton },
		{ StalkerInputMappingNames::Reload,           LOCTEXT("Reload", "Reload"),                          LOCTEXT("CatCombat", "Combat"),       EKeys::R },
		{ StalkerInputMappingNames::SwitchFireMode,   LOCTEXT("SwitchFireMode", "Switch Fire Mode"),        LOCTEXT("CatCombat", "Combat"),       EKeys::B },
		{ StalkerInputMappingNames::ToggleInventory,  LOCTEXT("ToggleInventory", "Toggle Inventory"),       LOCTEXT("CatInventory", "Inventory"), EKeys::Tab },
		{ StalkerInputMappingNames::PickWeapon1,      LOCTEXT("PickWeapon1", "Weapon Slot 1"),              LOCTEXT("CatInventory", "Inventory"), EKeys::One },
		{ StalkerInputMappingNames::PickWeapon2,      LOCTEXT("PickWeapon2", "Weapon Slot 2"),              LOCTEXT("CatInventory", "Inventory"), EKeys::Two },
		{ StalkerInputMappingNames::PickWeapon3,      LOCTEXT("PickWeapon3", "Weapon Slot 3"),              LOCTEXT("CatInventory", "Inventory"), EKeys::Three },
		{ StalkerInputMappingNames::UseBandage,       LOCTEXT("UseBandage", "Use Bandage"),                 LOCTEXT("CatInventory", "Inventory"), EKeys::Four },
		{ StalkerInputMappingNames::UseFirstAidKit,   LOCTEXT("UseFirstAidKit", "Use First Aid Kit"),       LOCTEXT("CatInventory", "Inventory"), EKeys::Five },
		{ StalkerInputMappingNames::Action,           LOCTEXT("UseAction", "Interact / Use"),               LOCTEXT("CatMisc", "Misc"),           EKeys::E },
		{ StalkerInputMappingNames::ToggleMap,        LOCTEXT("ToggleMap", "Toggle Map"),                   LOCTEXT("CatMisc", "Misc"),           EKeys::M },
		{ StalkerInputMappingNames::ToggleFlashlight, LOCTEXT("ToggleFlashlight", "Toggle Flashlight"),     LOCTEXT("CatMisc", "Misc"),           EKeys::F },
		{ StalkerInputMappingNames::ThrowBolt,        LOCTEXT("ThrowBolt", "Throw Bolt"),                   LOCTEXT("CatMisc", "Misc"),           EKeys::Six },
	};
	return Actions;
}

void UStalkerInputConfig::RegisterUserSettingsContexts(UEnhancedInputUserSettings& UserSettings) const
{
	const UInputMappingContext* Contexts[] = { IMC_Core, IMC_Movement, IMC_Character, IMC_Spectator };
	for (const UInputMappingContext* Context : Contexts)
	{
		if (Context && !UserSettings.IsMappingContextRegistered(Context))
		{
			UserSettings.RegisterInputMappingContext(Context);
		}
	}
}

FKey UStalkerInputConfig::GetBoundKey(const UEnhancedInputUserSettings& UserSettings, FName MappingName, EPlayerMappableKeySlot Slot)
{
	const UEnhancedPlayerMappableKeyProfile* Profile = UserSettings.GetActiveKeyProfile();
	if (!Profile)
	{
		return EKeys::Invalid;
	}

	const FKeyMappingRow* Row = Profile->FindKeyMappingRow(MappingName);
	if (!Row)
	{
		return EKeys::Invalid;
	}

	for (const FPlayerKeyMapping& Mapping : Row->Mappings)
	{
		if (Mapping.GetSlot() == Slot)
		{
			return Mapping.GetCurrentKey();
		}
	}

	return EKeys::Invalid;
}

bool UStalkerInputConfig::SetBoundKeys(UEnhancedInputUserSettings& UserSettings, FName MappingName,
	const FKey& PrimaryKey, const FKey& SecondaryKey, bool bSaveToDisk)
{
	if (!MappingName.IsValid())
	{
		return false;
	}

	const FKey EffectiveSecondary = (PrimaryKey.IsValid() && PrimaryKey == SecondaryKey) ? EKeys::Invalid : SecondaryKey;

	FGameplayTagContainer FailureReason;

	FMapPlayerKeyArgs PrimaryArgs;
	PrimaryArgs.MappingName = MappingName;
	PrimaryArgs.Slot = EPlayerMappableKeySlot::First;
	PrimaryArgs.NewKey = PrimaryKey;
	PrimaryArgs.bCreateMatchingSlotIfNeeded = true;
	UserSettings.MapPlayerKey(PrimaryArgs, FailureReason);

	if (!FailureReason.IsEmpty())
	{
		UE_LOG(LogStalkerSettings, Warning, TEXT("Failed to map primary key for %s: %s"),
			*MappingName.ToString(), *FailureReason.ToStringSimple());
		return false;
	}

	const bool bHadSecondary = GetBoundKey(UserSettings, MappingName, EPlayerMappableKeySlot::Second).IsValid();
	if (EffectiveSecondary.IsValid() || bHadSecondary)
	{
		FMapPlayerKeyArgs SecondaryArgs;
		SecondaryArgs.MappingName = MappingName;
		SecondaryArgs.Slot = EPlayerMappableKeySlot::Second;
		SecondaryArgs.NewKey = EffectiveSecondary;
		SecondaryArgs.bCreateMatchingSlotIfNeeded = EffectiveSecondary.IsValid();
		UserSettings.MapPlayerKey(SecondaryArgs, FailureReason);
	}

	UserSettings.ApplySettings();
	if (bSaveToDisk)
	{
		UserSettings.SaveSettings();
	}
	return FailureReason.IsEmpty();
}

bool UStalkerInputConfig::ResetAllBindingsToDefault(UEnhancedInputUserSettings& UserSettings, bool bSaveToDisk)
{
	const FString ActiveProfileId = UserSettings.GetActiveKeyProfileId();
	if (ActiveProfileId.IsEmpty())
	{
		return false;
	}

	FGameplayTagContainer FailureReason;
	UserSettings.ResetKeyProfileIdToDefault(ActiveProfileId, FailureReason);
	if (!FailureReason.IsEmpty())
	{
		UE_LOG(LogStalkerSettings, Warning, TEXT("Failed to reset key profile '%s': %s"),
			*ActiveProfileId, *FailureReason.ToStringSimple());
		return false;
	}

	UserSettings.ApplySettings();
	if (bSaveToDisk)
	{
		UserSettings.SaveSettings();
	}
	return true;
}

namespace
{
	bool TryParseLegacyControlKey(const FString& Value, FKey& OutKey)
	{
		TArray<FString> Fields;
		if (Value.ParseIntoArray(Fields, TEXT(","), false) != 5)
		{
			return false;
		}
		const FKey ParsedKey(*Fields[0]);
		// Legacy unbound entries were serialized as "None,False,False,False,False".
		OutKey = ParsedKey.IsValid() ? ParsedKey : EKeys::Invalid;
		return true;
	}
}

bool UStalkerInputConfig::ImportLegacyControlsCfg(UEnhancedInputUserSettings& UserSettings,
	UStalkerMPGameInstance& LegacySettings, bool bSaveToDisk)
{
	if (!LegacySettings.HasAnySettings(ESettingsType::Controls))
	{
		return false;
	}

	bool bImportedAny = false;
	for (const FStalkerMappableActionInfo& Info : GetOrderedMappableActions())
	{
		const FString PrimarySettingKey = Info.MappingName.ToString();
		const FString SecondarySettingKey = PrimarySettingKey + TEXT("Secondary");
		const bool bHasPrimary = LegacySettings.HasSetting(ESettingsType::Controls, PrimarySettingKey);
		const bool bHasSecondary = LegacySettings.HasSetting(ESettingsType::Controls, SecondarySettingKey);
		if (!bHasPrimary && !bHasSecondary)
		{
			continue;
		}

		FKey PrimaryKey = GetBoundKey(UserSettings, Info.MappingName, EPlayerMappableKeySlot::First);
		FKey SecondaryKey = GetBoundKey(UserSettings, Info.MappingName, EPlayerMappableKeySlot::Second);

		bool bRowChanged = false;
		if (bHasPrimary)
		{
			FKey ParsedPrimary;
			if (TryParseLegacyControlKey(LegacySettings.GetStringSettingValue(ESettingsType::Controls, PrimarySettingKey, TEXT("")), ParsedPrimary)
				&& ParsedPrimary != PrimaryKey)
			{
				PrimaryKey = ParsedPrimary;
				bRowChanged = true;
			}
		}

		if (bHasSecondary)
		{
			FKey ParsedSecondary;
			if (TryParseLegacyControlKey(LegacySettings.GetStringSettingValue(ESettingsType::Controls, SecondarySettingKey, TEXT("")), ParsedSecondary)
				&& ParsedSecondary != SecondaryKey)
			{
				SecondaryKey = ParsedSecondary;
				bRowChanged = true;
			}
		}

		if (bRowChanged && SetBoundKeys(UserSettings, Info.MappingName, PrimaryKey, SecondaryKey, false))
		{
			bImportedAny = true;
		}
	}

	if (bImportedAny)
	{
		UserSettings.ApplySettings();
		if (bSaveToDisk)
		{
			UserSettings.SaveSettings();
		}
		UE_LOG(LogStalkerSettings, Log, TEXT("Imported legacy key bindings from Controls.cfg into Enhanced Input User Settings"));
	}

	return bImportedAny;
}

#undef LOCTEXT_NAMESPACE
