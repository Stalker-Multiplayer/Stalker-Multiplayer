#if WITH_DEV_AUTOMATION_TESTS

#include "InputAction.h"
#include "InputMappingContext.h"
#include "Misc/AutomationTest.h"
#include "StalkerMP/Input/StalkerInputConfig.h"
#include "StalkerMP/StalkerMPGameInstance.h"
#include "UserSettings/EnhancedInputUserSettings.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStalkerEnhancedInputTest, "StalkerMP.Settings.Controls",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FStalkerEnhancedInputTest::RunTest(const FString& Parameters)
{
	const UStalkerInputConfig* Config = UStalkerInputConfig::Get();
	TestNotNull(TEXT("DA_StalkerInputConfig asset loads"), Config);
	if (!Config)
	{
		return false;
	}

	// Verify all Mapping Contexts exist
	TestNotNull(TEXT("IMC_Core"), Config->IMC_Core.Get());
	TestNotNull(TEXT("IMC_Movement"), Config->IMC_Movement.Get());
	TestNotNull(TEXT("IMC_Character"), Config->IMC_Character.Get());
	TestNotNull(TEXT("IMC_Spectator"), Config->IMC_Spectator.Get());
	TestNotNull(TEXT("IMC_DevTools"), Config->IMC_DevTools.Get());

	// Verify IA_Menu triggers while paused
	TestNotNull(TEXT("IA_Menu"), Config->IA_Menu.Get());
	if (Config->IA_Menu)
	{
		TestTrue(TEXT("IA_Menu triggers when paused"), Config->IA_Menu->bTriggerWhenPaused);
	}

	// Verify shared movement actions live in IMC_Movement (shared by Character and Spectator)
	if (Config->IMC_Movement)
	{
		TSet<const UInputAction*> MovementActions;
		for (const FEnhancedActionKeyMapping& Mapping : Config->IMC_Movement->GetMappings())
		{
			MovementActions.Add(Mapping.Action);
		}
		TestTrue(TEXT("IMC_Movement has IA_Look"), MovementActions.Contains(Config->IA_Look));
		TestTrue(TEXT("IMC_Movement has IA_MoveForward"), MovementActions.Contains(Config->IA_MoveForward));
		TestTrue(TEXT("IMC_Movement has IA_MoveBackward"), MovementActions.Contains(Config->IA_MoveBackward));
		TestTrue(TEXT("IMC_Movement has IA_StrafeLeft"), MovementActions.Contains(Config->IA_StrafeLeft));
		TestTrue(TEXT("IMC_Movement has IA_StrafeRight"), MovementActions.Contains(Config->IA_StrafeRight));
		TestTrue(TEXT("IMC_Movement has IA_Jump"), MovementActions.Contains(Config->IA_Jump));
		TestTrue(TEXT("IMC_Movement has IA_Crouch"), MovementActions.Contains(Config->IA_Crouch));
		TestTrue(TEXT("IMC_Movement has IA_Sprint"), MovementActions.Contains(Config->IA_Sprint));
		TestTrue(TEXT("IMC_Movement has IA_Walk"), MovementActions.Contains(Config->IA_Walk));
	}

	// Exercise isolated UEnhancedInputUserSettings without touching disk save slots
	UEnhancedInputUserSettings* UserSettings = NewObject<UEnhancedInputUserSettings>();
	FPlayerMappableKeyProfileCreationArgs ProfileArgs;
	ProfileArgs.ProfileType = UEnhancedPlayerMappableKeyProfile::StaticClass();
	ProfileArgs.ProfileStringIdentifier = TEXT("InputUserSettings.Profiles.Default");
	ProfileArgs.DisplayName = FText::FromString(TEXT("Default Profile"));
	ProfileArgs.bSetAsCurrentProfile = true;
	UEnhancedPlayerMappableKeyProfile* Profile = UserSettings->CreateNewKeyProfile(ProfileArgs);
	TestNotNull(TEXT("Default key profile created"), Profile);
	if (!Profile)
	{
		return false;
	}

	Config->RegisterUserSettingsContexts(*UserSettings);

	// Validate all 22 ordered mappable actions registered with unique names and matching defaults
	TSet<FName> SeenNames;
	const TArray<FStalkerMappableActionInfo>& OrderedActions = UStalkerInputConfig::GetOrderedMappableActions();
	TestEqual(TEXT("22 mappable actions"), OrderedActions.Num(), 22);

	for (const FStalkerMappableActionInfo& Info : OrderedActions)
	{
		const FString Label = Info.MappingName.ToString();
		TestFalse(Label + TEXT(" unique mapping name"), SeenNames.Contains(Info.MappingName));
		SeenNames.Add(Info.MappingName);

		// Read-only query must return default primary and invalid secondary without creating dirty entries
		const FKey Primary = UStalkerInputConfig::GetBoundKey(*UserSettings, Info.MappingName, EPlayerMappableKeySlot::First);
		const FKey Secondary = UStalkerInputConfig::GetBoundKey(*UserSettings, Info.MappingName, EPlayerMappableKeySlot::Second);
		TestEqual(Label + TEXT(" default primary key"), Primary, Info.DefaultKey);
		TestEqual(Label + TEXT(" secondary initially unbound"), Secondary, EKeys::Invalid);

		const FKeyMappingRow* Row = Profile->FindKeyMappingRow(Info.MappingName);
		TestNotNull(Label + TEXT(" mapping row registered"), Row);
		if (Row)
		{
			for (const FPlayerKeyMapping& Mapping : Row->Mappings)
			{
				TestFalse(Label + TEXT(" reading defaults does not dirty mapping"), Mapping.IsDirty());
			}
		}
	}

	// Test primary + secondary rebinding on Jump and Crouch (shared by Character and Spectator)
	for (const FName MappingName : { StalkerInputMappingNames::Jump, StalkerInputMappingNames::Crouch })
	{
		const FString Label = MappingName.ToString();
		TestTrue(Label + TEXT(" set primary K and secondary L"),
			UStalkerInputConfig::SetBoundKeys(*UserSettings, MappingName, EKeys::K, EKeys::L, false));
		TestEqual(Label + TEXT(" primary is K"),
			UStalkerInputConfig::GetBoundKey(*UserSettings, MappingName, EPlayerMappableKeySlot::First), EKeys::K);
		TestEqual(Label + TEXT(" secondary is L"),
			UStalkerInputConfig::GetBoundKey(*UserSettings, MappingName, EPlayerMappableKeySlot::Second), EKeys::L);

		// Verify IMC_Movement rebuild query resolves both K and L for the shared action
		if (Config->IMC_Movement)
		{
			const FEnhancedActionKeyMapping* IMCMapping = Config->IMC_Movement->GetMappings().FindByPredicate(
				[MappingName](const FEnhancedActionKeyMapping& Entry) { return Entry.GetMappingName() == MappingName; });
			TestNotNull(Label + TEXT(" exists in IMC_Movement"), IMCMapping);
			if (IMCMapping)
			{
				TArray<FKey> RebuiltKeys;
				Profile->GetPlayerMappedKeysForRebuildControlMappings(*IMCMapping, RebuiltKeys);
				TestTrue(Label + TEXT(" rebuilt keys contain primary K"), RebuiltKeys.Contains(EKeys::K));
				TestTrue(Label + TEXT(" rebuilt keys contain secondary L"), RebuiltKeys.Contains(EKeys::L));
			}
		}

		// Duplicate key in primary and secondary clears secondary
		TestTrue(Label + TEXT(" duplicate clears secondary"),
			UStalkerInputConfig::SetBoundKeys(*UserSettings, MappingName, EKeys::K, EKeys::K, false));
		TestEqual(Label + TEXT(" primary remains K"),
			UStalkerInputConfig::GetBoundKey(*UserSettings, MappingName, EPlayerMappableKeySlot::First), EKeys::K);
		TestEqual(Label + TEXT(" duplicate secondary cleared"),
			UStalkerInputConfig::GetBoundKey(*UserSettings, MappingName, EPlayerMappableKeySlot::Second), EKeys::Invalid);

		// Unbinding primary and secondary leaves action genuinely unbound (EKeys::Invalid, not default)
		TestTrue(Label + TEXT(" clear both slots"),
			UStalkerInputConfig::SetBoundKeys(*UserSettings, MappingName, EKeys::Invalid, EKeys::Invalid, false));
		TestEqual(Label + TEXT(" primary unbound"),
			UStalkerInputConfig::GetBoundKey(*UserSettings, MappingName, EPlayerMappableKeySlot::First), EKeys::Invalid);
		TestEqual(Label + TEXT(" secondary unbound"),
			UStalkerInputConfig::GetBoundKey(*UserSettings, MappingName, EPlayerMappableKeySlot::Second), EKeys::Invalid);
	}

	// Test ResetAllBindingsToDefault restores defaults and clears secondary slots
	TestTrue(TEXT("ResetAllBindingsToDefault succeeds"), UStalkerInputConfig::ResetAllBindingsToDefault(*UserSettings, false));
	TestEqual(TEXT("Jump restored to SpaceBar"),
		UStalkerInputConfig::GetBoundKey(*UserSettings, StalkerInputMappingNames::Jump, EPlayerMappableKeySlot::First), EKeys::SpaceBar);
	TestEqual(TEXT("Jump secondary cleared on reset"),
		UStalkerInputConfig::GetBoundKey(*UserSettings, StalkerInputMappingNames::Jump, EPlayerMappableKeySlot::Second), EKeys::Invalid);
	TestEqual(TEXT("Crouch restored to LeftControl"),
		UStalkerInputConfig::GetBoundKey(*UserSettings, StalkerInputMappingNames::Crouch, EPlayerMappableKeySlot::First), EKeys::LeftControl);

	// Test one-time legacy Controls.cfg import
	UStalkerMPGameInstance* LegacySettings = NewObject<UStalkerMPGameInstance>();
	LegacySettings->PutStringSettingValue(ESettingsType::Controls, TEXT("Jump"), TEXT("J,False,False,False,False"));
	LegacySettings->PutStringSettingValue(ESettingsType::Controls, TEXT("JumpSecondary"), TEXT("U,False,False,False,False"));
	LegacySettings->PutStringSettingValue(ESettingsType::Controls, TEXT("ThrowBolt"), TEXT("None,False,False,False,False"));
	TestTrue(TEXT("ImportLegacyControlsCfg imports custom keys"),
		UStalkerInputConfig::ImportLegacyControlsCfg(*UserSettings, *LegacySettings, false));
	TestEqual(TEXT("Imported Jump primary"),
		UStalkerInputConfig::GetBoundKey(*UserSettings, StalkerInputMappingNames::Jump, EPlayerMappableKeySlot::First), EKeys::J);
	TestEqual(TEXT("Imported Jump secondary"),
		UStalkerInputConfig::GetBoundKey(*UserSettings, StalkerInputMappingNames::Jump, EPlayerMappableKeySlot::Second), EKeys::U);
	TestEqual(TEXT("Imported unbound ThrowBolt"),
		UStalkerInputConfig::GetBoundKey(*UserSettings, StalkerInputMappingNames::ThrowBolt, EPlayerMappableKeySlot::First), EKeys::Invalid);

	return true;
}

#endif
