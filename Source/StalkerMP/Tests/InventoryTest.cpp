#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Components/ActorTestSpawner.h"
#include "StalkerMP/Items/ArmorItem.h"
#include "StalkerMP/Items/InventoryContents.h"
#include "StalkerMP/Items/MedicineItem.h"

TEST_CLASS_WITH_FLAGS(InventoryPlacement, "StalkerMP.Items", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
{
	FActorTestSpawner Spawner;
	FInventoryContents Contents;
	ABaseItem* Dropped = nullptr;

	TEST_METHOD(RejectedMoveKeepsBothPositions)
	{
		auto& First = Spawner.SpawnActor<AMedicineItem>({}, AMedicineItem::StaticClass());
		auto& Second = Spawner.SpawnActor<AMedicineItem>({}, AMedicineItem::StaticClass());
		const FIntPoint Grid(2, 1);
		const FIntPoint Left(0, 0);
		const FIntPoint Right(1, 0);
		ASSERT_THAT(IsTrue(Contents.TryPlace(&First, ESlotType::ST_None, Left, Grid, Dropped)));
		ASSERT_THAT(IsTrue(Contents.TryPlace(&Second, ESlotType::ST_None, Right, Grid, Dropped)));
		ASSERT_THAT(IsFalse(Contents.TryPlace(&First, ESlotType::ST_None, Right, Grid, Dropped)));
		ASSERT_THAT(IsFalse(Contents.TryPlace(&Second, ESlotType::ST_Armor, Right, Grid, Dropped)));
		ASSERT_THAT(IsFalse(Contents.CanFit(&First, FIntPoint(-1, 0), Grid)));
		ASSERT_THAT(IsFalse(Contents.CanFit(&First, FIntPoint(MAX_int32, 0), Grid)));
		ASSERT_THAT(IsTrue(Contents.At(Left) == &First && Contents.At(Right) == &Second));
		ASSERT_THAT(IsTrue(Contents.Remove(&First)));
		ASSERT_THAT(IsFalse(Contents.Remove(&First)));
		ASSERT_THAT(IsTrue(Contents.TryPlace(&Second, ESlotType::ST_None, Left, Grid, Dropped)));
		ASSERT_THAT(AreEqual(1, Contents.Backpack.Num()));
		ASSERT_THAT(IsTrue(Contents.At(Left) == &Second && !Contents.At(Right)));
	}

	TEST_METHOD(SwapReusesFreedSpaceBeforeDropping)
	{
		auto& First = Spawner.SpawnActor<AArmorItem>({}, AArmorItem::StaticClass());
		auto& Second = Spawner.SpawnActor<AArmorItem>({}, AArmorItem::StaticClass());
		auto& Third = Spawner.SpawnActor<AArmorItem>({}, AArmorItem::StaticClass());
		const FIntPoint Grid(1, 1);
		const FIntPoint Cell(0, 0);
		ASSERT_THAT(IsTrue(Contents.TryPlace(&First, ESlotType::ST_Armor, Cell, Grid, Dropped)));
		ASSERT_THAT(IsTrue(Contents.TryPlace(&Second, ESlotType::ST_None, Cell, Grid, Dropped)));
		ASSERT_THAT(IsTrue(Contents.TryPlace(&Second, ESlotType::ST_Armor, Cell, Grid, Dropped)));
		ASSERT_THAT(IsTrue(!Dropped && Contents.Armor.Get() == &Second && Contents.At(Cell) == &First));
		ASSERT_THAT(IsTrue(Contents.TryPlace(&Third, ESlotType::ST_Armor, Cell, Grid, Dropped)));
		ASSERT_THAT(IsTrue(Dropped == &Second && !Contents.Contains(&Second)));
		ASSERT_THAT(IsTrue(Contents.Armor.Get() == &Third && Contents.At(Cell) == &First));
		ASSERT_THAT(AreEqual(2, Contents.GetItems().Num()));
	}
};

#endif
