// Fill out your copyright notice in the Description page of Project Settings.

#include "DeadBodyInventoryUI.h"

#include "StalkerMP/Items/HUD/ItemWidget.h"
#include "StalkerMP/Items/HUD/InventorySlotWidget.h"
#include "StalkerMP/Items/HUD/InventoryBackpackWidget.h"
#include "StalkerMP/Items/DeadBodyBackpack.h"
#include "StalkerMP/Items/BaseItem.h"


void UDeadBodyInventoryUI::SetDeadBodyBackpack(ADeadBodyBackpack* DeadBodyBackpack)
{
	if (UInventoryBackpackWidget* BackpackWidget = GetInventoryBackpackWidget())
	{
		BackpackWidget->ClearItemWidgets();
	}
	if (UInventorySlotWidget* ArmorSlot = GetArmorInventorySlotWidget())
	{
		ArmorSlot->ClearItemWidgets();
	}
	if (UInventorySlotWidget* Weapon1Slot = GetWeapon1InventorySlotWidget())
	{
		Weapon1Slot->ClearItemWidgets();
	}
	if (UInventorySlotWidget* Weapon2Slot = GetWeapon2InventorySlotWidget())
	{
		Weapon2Slot->ClearItemWidgets();
	}

	if (IsValid(DeadBodyBackpack))
	{
		GetInventoryBackpackWidget()->SetBackpackSize(DeadBodyBackpack->GetBackpackSize());
		TArray<FDeadBodyBackpackItemWrapper> ItemsInBackpack;
		DeadBodyBackpack->GetItemsInBackpack(ItemsInBackpack);
		for (const FDeadBodyBackpackItemWrapper& Entry : ItemsInBackpack)
		{
			if (IsValid(Entry.Item))
			{
				GetInventoryBackpackWidget()->AddItemWidget(Entry.Item->GetItemWidget(), Entry.InventoryPosition);
			}
		}

		ABaseItem* ArmorItem = DeadBodyBackpack->GetArmorItem();
		if (IsValid(ArmorItem) && ArmorItem->GetItemWidget())
		{
			GetArmorInventorySlotWidget()->AddItemWidget(ArmorItem->GetItemWidget());
		}

		ABaseItem* WeaponSlot1Item = DeadBodyBackpack->GetWeaponSlot1Item();
		if (IsValid(WeaponSlot1Item) && WeaponSlot1Item->GetItemWidget())
		{
			GetWeapon1InventorySlotWidget()->AddItemWidget(WeaponSlot1Item->GetItemWidget());
		}

		ABaseItem* WeaponSlot2Item = DeadBodyBackpack->GetWeaponSlot2Item();
		if (IsValid(WeaponSlot2Item) && WeaponSlot2Item->GetItemWidget())
		{
			GetWeapon2InventorySlotWidget()->AddItemWidget(WeaponSlot2Item->GetItemWidget());
		}
	}
}

void UDeadBodyInventoryUI::OnItemGone(UItemWidget* ItemWidget)
{
	if (IsValid(ItemWidget))
	{
		ItemWidget->RemoveFromParent();
	}
}
