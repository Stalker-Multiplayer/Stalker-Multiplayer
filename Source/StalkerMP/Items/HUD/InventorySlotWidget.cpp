// Fill out your copyright notice in the Description page of Project Settings.

#include "InventorySlotWidget.h"

#include "StalkerMP/Items/HUD/ItemWidget.h"
#include "StalkerMP/Items/BaseItem.h"
#include "StalkerMP/Items/InventoryComponent.h"

#include "Components/CanvasPanel.h"
#include "Blueprint/DragDropOperation.h"



// ------------------------------------------------------------------------- Engine override --------------------------------------------------------------------------

bool UInventorySlotWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	UItemWidget* Widget = InOperation ? Cast<UItemWidget>(InOperation->Payload) : nullptr;
	if (!InventoryComponent || !Widget || !IsValid(Widget->GetItem()) || SlotType == ESlotType::ST_None)
	{
		return false;
	}
	InventoryComponent->Server_MoveItem(Widget->GetItem(), SlotType, FIntPoint::ZeroValue);
	return true;
}

void UInventorySlotWidget::AddItemWidget(UItemWidget* ItemWidget)
{
	if (!IsValid(ItemWidget))
	{
		return;
	}
	UCanvasPanel* Canvas = GetCanvasPanel();
	if (Canvas && ItemWidget->GetParent() != Canvas)
	{
		ItemWidget->RemoveFromParent();
		Canvas->AddChildToCanvas(ItemWidget);
		ItemWidget->FixIconSize();
	}
}
