#if WITH_DEV_AUTOMATION_TESTS

#include "StalkerMP/Items/FirearmWeaponItem.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemInitializationTest, "StalkerMP.Items.BeforeBeginPlay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FItemInitializationTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Test world"), World))
	{
		return false;
	}

	// These two classes use different initial modes on Develop. Neither can be zero.
	auto CheckItem = [this, World](const TCHAR* Path, int32 ExpectedMode, int32 ModeCount)
	{
		UClass* Class = LoadClass<AFirearmWeaponItem>(nullptr, Path);
		if (!TestNotNull(Path, Class))
		{
			return;
		}
		AFirearmWeaponItem* Item = World->SpawnActor<AFirearmWeaponItem>(Class);
		if (TestNotNull(TEXT("Spawned item"), Item))
		{
			TestFalse(TEXT("Client BeginPlay still pending"), Item->HasActorBegunPlay());
			TestEqual(Path, Item->GetFireRoundMode(), ExpectedMode);
			Item->SwitchFireRoundMode();
			TestNotEqual(TEXT("Mode changed"), Item->GetFireRoundMode(), ExpectedMode);
			for (int32 i = 1; i < ModeCount; ++i)
			{
				Item->SwitchFireRoundMode();
			}
			TestEqual(TEXT("Mode wrapped"), Item->GetFireRoundMode(), ExpectedMode);
		}
	};
	CheckItem(TEXT("/Game/Items/Weapons/bm-16/bm-16_WeaponItemBP.bm-16_WeaponItemBP_C"), 1, 2);
	CheckItem(TEXT("/Game/Items/Weapons/mp5/mp5_WeaponItemBP.mp5_WeaponItemBP_C"), -1, 3);

	World->DestroyWorld(false);
	return true;
}

#endif
