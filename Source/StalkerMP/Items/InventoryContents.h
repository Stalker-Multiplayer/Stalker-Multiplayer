#pragma once

#include "CoreMinimal.h"
#include "StalkerMP/DataClasses/GlobalEnums.h"
#include "InventoryContents.generated.h"

class ABaseItem;
class AArmorItem;
class ABaseWeaponItem;

USTRUCT()
struct FBackpackEntry
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<ABaseItem> Item;

	UPROPERTY()
	FIntPoint Position = FIntPoint::ZeroValue;
};

// The grid and equipment slots are the complete transferable inventory.
// The permanent third slot belongs to the pawn and is never part of a transfer.
USTRUCT()
struct FInventoryContents
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FBackpackEntry> Backpack;

	UPROPERTY()
	TObjectPtr<AArmorItem> Armor;

	UPROPERTY()
	TObjectPtr<ABaseWeaponItem> Weapon1;

	UPROPERTY()
	TObjectPtr<ABaseWeaponItem> Weapon2;

	bool Contains(const ABaseItem* Item) const;
	TArray<ABaseItem*> GetItems() const;
	bool Remove(ABaseItem* Item);
	ABaseItem* At(FIntPoint Cell) const;
	bool CanFit(ABaseItem* Item, FIntPoint Position, FIntPoint Size) const;
	FIntPoint FindSpace(ABaseItem* Item, FIntPoint Size) const;

	// Work on a copy until both the destination and the displaced item's place are known.
	bool TryPlace(ABaseItem* Item, ESlotType Slot, FIntPoint Position, FIntPoint Size, ABaseItem*& OutDrop);
};
