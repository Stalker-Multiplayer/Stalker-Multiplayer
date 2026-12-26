#pragma once

#include "CoreMinimal.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "StalkerMP/DataClasses/GlobalEnums.h"
#include "InventoryContents.generated.h"

class ABaseItem;
class AArmorItem;
class ABaseWeaponItem;

USTRUCT()
struct FBackpackEntry : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<ABaseItem> Item;

	UPROPERTY()
	FIntPoint Position = FIntPoint::ZeroValue;
};

USTRUCT()
struct FBackpackEntryList : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FBackpackEntry> Items;

	// Non-replicated client callback invoked once per replicated delta batch (add, change, remove, or GUID resolve).
	TFunction<void()> OnChanged;

	FBackpackEntryList() = default;
	FBackpackEntryList(const FBackpackEntryList& Other)
		: FFastArraySerializer(Other)
		, Items(Other.Items)
		, OnChanged(Other.OnChanged)
	{
	}
	FBackpackEntryList& operator=(const FBackpackEntryList& Other)
	{
		if (this != &Other)
		{
			FFastArraySerializer::operator=(Other);
			Items = Other.Items;
			// Preserve an already-bound instance callback when Unreal copies default/archetype properties.
			if (Other.OnChanged)
			{
				OnChanged = Other.OnChanged;
			}
		}
		return *this;
	}

	void PostReplicatedReceive(const FFastArraySerializer::FPostReplicatedReceiveParameters& Parameters);

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FBackpackEntry, FBackpackEntryList>(Items, DeltaParms, *this);
	}

	// Server-side delta helpers that preserve ReplicationIDs on unchanged items.
	bool SyncFrom(const TArray<FBackpackEntry>& Desired);
	bool RemoveItem(const ABaseItem* Item);
	bool Clear();
};

template<>
struct TStructOpsTypeTraits<FBackpackEntryList> : public TStructOpsTypeTraitsBase2<FBackpackEntryList>
{
	enum
	{
		WithNetDeltaSerializer = true,
	};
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
