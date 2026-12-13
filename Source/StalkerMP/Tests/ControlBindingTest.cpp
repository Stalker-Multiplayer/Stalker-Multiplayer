#include "StalkerMP/Input/ControlBinding.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "GameFramework/InputSettings.h"
#include "GameFramework/PlayerInput.h"
#include "Misc/AutomationTest.h"
#include "StalkerMP/StalkerMPGameInstance.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FControlBindingTest, "StalkerMP.Settings.Controls",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FControlBindingTest::RunTest(const FString& Parameters)
{
	// Exercise isolated objects without loading or writing the player's configuration.
	UStalkerMPGameInstance* Settings = NewObject<UStalkerMPGameInstance>();
	UInputSettings* Input = NewObject<UInputSettings>();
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
		TArray<FInputActionKeyMapping> Buttons;
		TArray<FInputAxisKeyMapping> Axes;
		Input->GetActionMappingByName(Binding.Name, Buttons);
		Input->GetAxisMappingByName(Binding.Name, Axes);
		TestEqual(Name + TEXT(" character actions"), Buttons.Num(), 2);
		TestEqual(Name + TEXT(" spectator axes"), Axes.Num(), 2);
		for (const auto& Axis : Axes)
		{
			TestEqual(Name + TEXT(" spectator direction"), Axis.Scale, Binding.Action == EPlayerAction::Jump ? 1.f : -1.f);
		}
		Binding.Apply(*Input, FInputChord(), FInputChord());
		Buttons.Reset();
		Axes.Reset();
		Input->GetActionMappingByName(Binding.Name, Buttons);
		Input->GetAxisMappingByName(Binding.Name, Axes);
		TestEqual(Name + TEXT(" clear both keys"), Buttons.Num() + Axes.Num(), 0);
	}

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
