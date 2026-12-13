// Fill out your copyright notice in the Description page of Project Settings.

#include "InventorySlotWidget.h"

#include "StalkerMP/Items/HUD/ItemWidget.h"
#include "StalkerMP/Items/HUD/ItemDragWidget.h"
#include "StalkerMP/Items/ArmorItem.h"
#include "StalkerMP/Items/BaseWeaponItem.h"
#include "StalkerMP/Items/InventoryComponent.h"

#include "Components/CanvasPanel.h"
#include "Blueprint/DragDropOperation.h"



// ------------------------------------------------------------------------- Engine override --------------------------------------------------------------------------

bool UInventorySlotWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	if (InventoryComponent && InOperation)
	{
		if (UItemWidget* ItemWidget = Cast<UItemWidget>(InOperation->Payload)) {
			if (UItemDragWidget* DragWidget = Cast<UItemDragWidget>(InOperation->DefaultDragVisual)) {
				switch (SlotType)
				{
				case ESlotType::ST_Armor: {
					if (AArmorItem* ArmorItem = Cast<AArmorItem>(ItemWidget->GetItem())) {
						InventoryComponent->Armor_Server_PutItem(ArmorItem);
					}
				}
										  break;
				case ESlotType::ST_Weapon1: {
					if (ABaseWeaponItem* WeaponItem = Cast<ABaseWeaponItem>(ItemWidget->GetItem())) {
						InventoryComponent->Weapon1_Server_PutItem(WeaponItem);
					}
				}
											break;
				case ESlotType::ST_Weapon2: {
					if (ABaseWeaponItem* WeaponItem = Cast<ABaseWeaponItem>(ItemWidget->GetItem())) {
						InventoryComponent->Weapon2_Server_PutItem(WeaponItem);
					}
				}
											break;
				}

				return true;
			}
		}
	}

	return false;
}



// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

void UInventorySlotWidget::AddItemWidget(UItemWidget* ItemWidget)
{
	if (!IsValid(ItemWidget))
	{
		return;
	}

	ItemWidget->RemoveFromParent();
	if (UCanvasPanel* Canvas = GetCanvasPanel())
	{
		Canvas->AddChildToCanvas(ItemWidget);
	}
	ItemWidget->FixIconSize();
}

void UInventorySlotWidget::ClearItemWidgets()
{
	UCanvasPanel* Canvas = GetCanvasPanel();
	if (!Canvas)
	{
		return;
	}

	for (int32 Index = Canvas->GetChildrenCount() - 1; Index >= 0; --Index)
	{
		if (UItemWidget* ChildItem = Cast<UItemWidget>(Canvas->GetChildAt(Index)))
		{
			ChildItem->RemoveFromParent();
		}
	}
}