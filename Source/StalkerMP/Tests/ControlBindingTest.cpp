#include "StalkerMP/Input/ControlBinding.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "GameFramework/PlayerInput.h"
#include "Misc/AutomationTest.h"
#include "StalkerMP/StalkerMPGameInstance.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FControlBindingTest, "StalkerMP.Settings.Controls",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FControlBindingTest::RunTest(const FString& Parameters)
{
	// Exercise isolated objects without loading or writing the player's configuration.
	UStalkerMPGameInstance* Settings = NewObject<UStalkerMPGameInstance>();
	UPlayerInput* Input = NewObject<UPlayerInput>();
	UStalkerMPGameInstance* OtherSettings = NewObject<UStalkerMPGameInstance>();
	UPlayerInput* OtherInput = NewObject<UPlayerInput>();
	int32 OtherNotifications = 0;
	OtherSettings->OnStringSettingValueUpdatedDelegate.AddLambda([&OtherNotifications](FString, FString) { ++OtherNotifications; });
	FControlBinding::ApplyAll(*OtherInput, *OtherSettings);
	const TArray<FInputActionKeyMapping> OtherButtons = OtherInput->ActionMappings;
	TSet<EPlayerAction> Actions;
	TSet<FName> Names;
	for (const FControlBinding& Binding : FControlBinding::All())
	{
		const FString Name = Binding.Name.ToString();
		TestFalse(Name + TEXT(" duplicate action"), Actions.Contains(Binding.Action));
		TestFalse(Name + TEXT(" duplicate config key"), Names.Contains(Binding.Name));
		Actions.Add(Binding.Action);
		Names.Add(Binding.Name);
		TestTrue(Name + TEXT(" default"), Binding.ReadKey(*Settings, false).Key == Binding.DefaultKey);
		TestTrue(Name + TEXT(" secondary initially empty"), Binding.ReadKey(*Settings, true).Key == EKeys::Invalid);

		if (Binding.Action != EPlayerAction::Jump && Binding.Action != EPlayerAction::Crouch)
		{
			continue;
		}
		const FInputChord Primary(EKeys::K, true, false, true, false);
		const FInputChord Secondary(EKeys::L);
		Binding.StoreKeys(*Settings, Primary, Secondary);
		TestEqual(Name + TEXT(" modifier order"), Settings->GetStringSettingValue(
			ESettingsType::Controls, Name, TEXT("")), FString(TEXT("K,True,False,True,False")));
		TestTrue(Name + TEXT(" primary round trip"), Binding.ReadKey(*Settings, false) == Primary);
		TestTrue(Name + TEXT(" secondary round trip"), Binding.ReadKey(*Settings, true) == Secondary);

		Binding.Apply(*Input, Primary, Secondary);
		auto ButtonsForAction = [&Binding](const FInputActionKeyMapping& Mapping) { return Mapping.ActionName == Binding.Name; };
		auto AxesForAction = [&Binding](const FInputAxisKeyMapping& Mapping) { return Mapping.AxisName == Binding.Name; };
		const auto Buttons = Input->ActionMappings.FilterByPredicate(ButtonsForAction);
		const auto Axes = Input->AxisMappings.FilterByPredicate(AxesForAction);
		TestEqual(Name + TEXT(" character actions"), Buttons.Num(), 2);
		TestEqual(Name + TEXT(" spectator axes"), Axes.Num(), 2);
		for (const auto& Axis : Axes)
		{
			TestEqual(Name + TEXT(" spectator direction"), Axis.Scale, Binding.Action == EPlayerAction::Jump ? 1.f : -1.f);
		}
		const FInputChord SameKey(EKeys::K);
		Binding.StoreKeys(*Settings, Primary, SameKey);
		FControlBinding::ApplyAll(*Input, *Settings);
		TestEqual(Name + TEXT(" two distinct chords"), Input->ActionMappings.FilterByPredicate(ButtonsForAction).Num(), 2);
		TestEqual(Name + TEXT(" shared axis counts once"), Input->AxisMappings.FilterByPredicate(AxesForAction).Num(), 1);
		TestTrue(Name + TEXT(" secondary survives reload"), Binding.ReadKey(*Settings, true) == SameKey);

		Binding.StoreKeys(*Settings, FInputChord(), FInputChord());
		FControlBinding::ApplyAll(*Input, *Settings);
		TestFalse(Name + TEXT(" clear both actions"), Input->ActionMappings.ContainsByPredicate(ButtonsForAction));
		TestFalse(Name + TEXT(" clear both axes"), Input->AxisMappings.ContainsByPredicate(AxesForAction));
	}
	TestEqual(TEXT("Other GameInstance receives no setting changes"), OtherNotifications, 0);
	TestTrue(TEXT("Other player's inputs are unchanged"), OtherInput->ActionMappings == OtherButtons);
	TestEqual(TEXT("Applying defaults did not write them"), OtherSettings->GetStringSettingValue(
		ESettingsType::Controls, TEXT("Jump"), TEXT("missing")), FString(TEXT("missing")));
	OtherSettings->OnStringSettingValueUpdatedDelegate.Clear();

	const UEnum* Enum = StaticEnum<EPlayerAction>();
	for (int32 Index = 0; Index < Enum->NumEnums() - 1; ++Index)
	{
		const EPlayerAction Action = static_cast<EPlayerAction>(Enum->GetValueByIndex(Index));
		if (Action != EPlayerAction::None)
		{
			TestTrue(Enum->GetNameStringByIndex(Index) + TEXT(" has a binding"), Actions.Contains(Action));
		}
	}
	return true;
}
#endif
