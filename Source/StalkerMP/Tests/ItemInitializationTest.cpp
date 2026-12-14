#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Components/ActorTestSpawner.h"
#include "StalkerMP/Items/FirearmWeaponItem.h"

TEST_CLASS_WITH_FLAGS(BeforeBeginPlay, "StalkerMP.Items", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
{
	FActorTestSpawner Spawner;

	void CheckItem(const TCHAR* Path, int32 ExpectedMode, int32 ModeCount)
	{
		UClass* Class = LoadClass<AFirearmWeaponItem>(nullptr, Path);
		ASSERT_THAT(IsNotNull(Class, Path));
		auto& Item = Spawner.SpawnActor<AFirearmWeaponItem>({}, Class);
		ASSERT_THAT(IsFalse(Item.HasActorBegunPlay()));
		ASSERT_THAT(AreEqual(ExpectedMode, Item.GetFireRoundMode()));
		Item.SwitchFireRoundMode();
		ASSERT_THAT(IsTrue(Item.GetFireRoundMode() != ExpectedMode));
		for (int32 Index = 1; Index < ModeCount; ++Index)
		{
			Item.SwitchFireRoundMode();
		}
		ASSERT_THAT(AreEqual(ExpectedMode, Item.GetFireRoundMode()));
	}

	TEST_METHOD(TwoModes)
	{
		CheckItem(TEXT("/Game/Items/Weapons/bm-16/bm-16_WeaponItemBP.bm-16_WeaponItemBP_C"), 1, 2);
	}

	TEST_METHOD(ThreeModes)
	{
		CheckItem(TEXT("/Game/Items/Weapons/mp5/mp5_WeaponItemBP.mp5_WeaponItemBP_C"), -1, 3);
	}
};

#endif
