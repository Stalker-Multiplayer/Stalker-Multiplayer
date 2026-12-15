#include "InventoryContents.h"

#include "ArmorItem.h"
#include "BaseWeaponItem.h"
#include "Math/IntRect.h"

bool FInventoryContents::Contains(const ABaseItem* Item) const
{
	return Item && (Armor.Get() == Item || Weapon1.Get() == Item || Weapon2.Get() == Item
		|| Backpack.ContainsByPredicate([Item](const FBackpackEntry& Entry) { return Entry.Item == Item; }));
}

TArray<ABaseItem*> FInventoryContents::GetItems() const
{
	TArray<ABaseItem*> Items;
	Items.Reserve(Backpack.Num() + 3);
	for (const FBackpackEntry& Entry : Backpack)
	{
		if (IsValid(Entry.Item))
		{
			Items.Add(Entry.Item.Get());
		}
	}
	if (IsValid(Armor)) { Items.Add(Armor.Get()); }
	if (IsValid(Weapon1)) { Items.Add(Weapon1.Get()); }
	if (IsValid(Weapon2)) { Items.Add(Weapon2.Get()); }
	return Items;
}

bool FInventoryContents::Remove(ABaseItem* Item)
{
	if (!Item) { return false; }
	if (Armor.Get() == Item) { Armor = nullptr; return true; }
	if (Weapon1.Get() == Item) { Weapon1 = nullptr; return true; }
	if (Weapon2.Get() == Item) { Weapon2 = nullptr; return true; }
	return Backpack.RemoveAll([Item](const FBackpackEntry& Entry) { return Entry.Item == Item; }) > 0;
}

ABaseItem* FInventoryContents::At(FIntPoint Cell) const
{
	for (const FBackpackEntry& Entry : Backpack)
	{
		if (IsValid(Entry.Item) && FIntRect(Entry.Position, Entry.Position + Entry.Item->GetInventorySize()).Contains(Cell))
		{
			return Entry.Item.Get();
		}
	}
	return nullptr;
}

bool FInventoryContents::CanFit(ABaseItem* Item, FIntPoint Position, FIntPoint Size) const
{
	if (!IsValid(Item) || Position.X < 0 || Position.Y < 0)
	{
		return false;
	}
	const FIntPoint Extent = Item->GetInventorySize();
	if (Extent.X <= 0 || Extent.Y <= 0 || Extent.X > Size.X || Extent.Y > Size.Y
		|| Position.X > Size.X - Extent.X || Position.Y > Size.Y - Extent.Y)
	{
		return false;
	}
	const FIntRect Bounds(Position, Position + Extent);
	for (const FBackpackEntry& Entry : Backpack)
	{
		if (Entry.Item != Item && IsValid(Entry.Item)
			&& Bounds.Intersect(FIntRect(Entry.Position, Entry.Position + Entry.Item->GetInventorySize())))
		{
			return false;
		}
	}
	return true;
}

FIntPoint FInventoryContents::FindSpace(ABaseItem* Item, FIntPoint Size) const
{
	for (int32 Y = 0; Y < Size.Y; ++Y)
	{
		for (int32 X = 0; X < Size.X; ++X)
		{
			if (CanFit(Item, FIntPoint(X, Y), Size))
			{
				return FIntPoint(X, Y);
			}
		}
	}
	return FIntPoint(INDEX_NONE, INDEX_NONE);
}

bool FInventoryContents::TryPlace(ABaseItem* Item, ESlotType Slot, FIntPoint Position, FIntPoint Size, ABaseItem*& OutDrop)
{
	OutDrop = nullptr;
	if (!IsValid(Item))
	{
		return false;
	}
	if (Slot == ESlotType::ST_None)
	{
		if (!CanFit(Item, Position, Size))
		{
			return false;
		}
		Remove(Item);
		FBackpackEntry& Entry = Backpack.AddDefaulted_GetRef();
		Entry.Item = Item;
		Entry.Position = Position;
		return true;
	}

	ABaseItem* Displaced = nullptr;
	if (Slot == ESlotType::ST_Armor)
	{
		AArmorItem* NewArmor = Cast<AArmorItem>(Item);
		if (!NewArmor || NewArmor == Armor) { return false; }
		Remove(Item);
		Displaced = Armor.Get();
		Armor = NewArmor;
	}
	else if (Slot == ESlotType::ST_Weapon1 || Slot == ESlotType::ST_Weapon2)
	{
		ABaseWeaponItem* Equipment = Cast<ABaseWeaponItem>(Item);
		auto& Target = Slot == ESlotType::ST_Weapon1 ? Weapon1 : Weapon2;
		auto& Other = Slot == ESlotType::ST_Weapon1 ? Weapon2 : Weapon1;
		if (!Equipment || Equipment == Target) { return false; }
		Remove(Item);
		if (!Other)
		{
			Other = Target;
		}
		else
		{
			Displaced = Target.Get();
		}
		Target = Equipment;
	}
	else
	{
		return false;
	}

	if (IsValid(Displaced))
	{
		// Preserve the existing swap rule. A full grid leaves the previous item on the ground.
		const FIntPoint Space = FindSpace(Displaced, Size);
		if (Space.X == INDEX_NONE)
		{
			OutDrop = Displaced;
		}
		else
		{
			FBackpackEntry& Entry = Backpack.AddDefaulted_GetRef();
			Entry.Item = Displaced;
			Entry.Position = Space;
		}
	}
	return true;
}
