// Fill out your copyright notice in the Description page of Project Settings.

#include "ItemWidget.h"

#include "StalkerMP/Items/HUD/InventoryUI.h"
#include "StalkerMP/Items/HUD/ItemDragWidget.h"
#include "StalkerMP/Items/BaseItem.h"
#include "StalkerMP/Items/InventoryComponent.h"
#include "GameFramework/Pawn.h"
#include "StalkerMP/Items/BaseStackableItem.h"
#include "StalkerMP/UI/TooltipWidget.h"

#include "Components/CanvasPanelSlot.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/DragDropOperation.h"




// ------------------------------------------------------------------------- Engine override --------------------------------------------------------------------------

void UItemWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// The Blueprint's desired size override only applies once the Slate image exists.
	if (IsValid(Item))
	{
		SetIconImage(Item->GetIconImageTexture(), IconImageSize);
	}
}

void UItemWidget::Interact()
{
	APawn* Pawn = GetOwningPlayerPawn();
	UInventoryComponent* Inventory = Pawn ? Pawn->FindComponentByClass<UInventoryComponent>() : nullptr;
	if (!Inventory || !IsValid(Item))
	{
		return;
	}
	if (!Inventory->GetContents().Contains(Item))
	{
		Inventory->Server_PickupItem(Item);
	}
	else if (Item->IsCanBeUsed())
	{
		Item->Server_Use();
	}
}

FReply UItemWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!IsValid(Item))
	{
		return UWidgetBlueprintLibrary::Unhandled().NativeReply;
	}

	if (InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
	{
		DragOffset = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
		return UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton).NativeReply;
	} else if (InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton))
	{
		Interact();
		return UWidgetBlueprintLibrary::Handled().NativeReply;
	}

	return UWidgetBlueprintLibrary::Unhandled().NativeReply;
}

FReply UItemWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!IsValid(Item))
	{
		return UWidgetBlueprintLibrary::Unhandled().NativeReply;
	}

	if (InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
	{
		Interact();
		return UWidgetBlueprintLibrary::Handled().NativeReply;
	}

	return UWidgetBlueprintLibrary::Unhandled().NativeReply;
}

void UItemWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	if (!IsValid(Item) || !ItemDragWidgetClass)
	{
		return;
	}

	UItemDragWidget* ItemDragWidget = CreateWidget<UItemDragWidget>(this, ItemDragWidgetClass.Get());
	if (!ItemDragWidget)
	{
		return;
	}
	ItemDragWidget->SetIconImage(Item->GetIconImageTexture(), IconImageSize);
	ItemDragWidget->DragOffset = DragOffset;

	UDragDropOperation* DragDropOperation = UWidgetBlueprintLibrary::CreateDragDropOperation(UDragDropOperation::StaticClass());

	DragDropOperation->Payload = this;
	DragDropOperation->DefaultDragVisual = ItemDragWidget;
	DragDropOperation->Pivot = EDragPivot::MouseDown;
	DragDropOperation->Offset = FVector2D(0, 0);

	OutOperation = DragDropOperation;
}




// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

void UItemWidget::SetItem(ABaseItem* TheItem)
{
	Item = TheItem;
	if (!IsValid(Item))
	{
		StackableItem = nullptr;
		SetToolTip(nullptr);
		return;
	}

	IconImageSize = FVector2D(Item->GetInventorySize().X * UInventoryUI::CELL_SIZE_PIXELS, Item->GetInventorySize().Y * UInventoryUI::CELL_SIZE_PIXELS);
	if (GetCachedWidget().IsValid())
	{
		SetIconImage(Item->GetIconImageTexture(), IconImageSize);
	}
	FixIconSize();

	StackableItem = Cast<ABaseStackableItem>(Item);

	if (Item->TooltipWidgetClass)
	{
		UTooltipWidget* TooltipWidget = CreateWidget<UTooltipWidget>(GetOwningPlayer(), Item->TooltipWidgetClass.Get());
		if (TooltipWidget)
		{
			TooltipWidget->SetTexts(Item->GetItemName(), Item->GetItemDetails());
			SetToolTip(TooltipWidget);
		}
	}
}

void UItemWidget::FixIconSize()
{
	UCanvasPanelSlot* CanvasPanelSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(this);
	if (CanvasPanelSlot)
	{
		CanvasPanelSlot->SetSize(IconImageSize);
	}
}

int UItemWidget::GetStackSize()
{
	if (IsValid(StackableItem)) {
		return StackableItem->GetStackSize();
	}

	return -1;
}
