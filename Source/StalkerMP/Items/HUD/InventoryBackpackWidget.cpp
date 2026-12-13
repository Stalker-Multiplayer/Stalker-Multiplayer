// Fill out your copyright notice in the Description page of Project Settings.

#include "InventoryBackpackWidget.h"

#include "StalkerMP/Items/BaseStackableItem.h"
#include "StalkerMP/Items/HUD/InventoryUI.h"
#include "StalkerMP/Items/HUD/ItemWidget.h"
#include "StalkerMP/Items/HUD/ItemDragWidget.h"
#include "StalkerMP/Items/InventoryComponent.h"

#include "Runtime/UMG/Public/Blueprint/WidgetLayoutLibrary.h"
#include "Runtime/UMG/Public/Components/CanvasPanelSlot.h"
#include "Blueprint/DragDropOperation.h"
#include "Components/CanvasPanel.h"




// ------------------------------------------------------------------------- Engine override --------------------------------------------------------------------------

bool UInventoryBackpackWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	if (InventoryComponent && InOperation)
	{
		if (UItemWidget* ItemWidget = Cast<UItemWidget>(InOperation->Payload)) {
			if (UItemDragWidget* DragWidget = Cast<UItemDragWidget>(InOperation->DefaultDragVisual)) {

				FVector2D Position = InGeometry.AbsoluteToLocal(InDragDropEvent.GetScreenSpacePosition()) - DragWidget->DragOffset;

				int X = round(Position.X / UInventoryUI::CELL_SIZE_PIXELS);
				int Y = round(Position.Y / UInventoryUI::CELL_SIZE_PIXELS);

				if (ABaseStackableItem* TheStackableItem = Cast<ABaseStackableItem>(ItemWidget->GetItem()))
				{
					if (InventoryComponent->Backpack_CanAddToStackAt(TheStackableItem, X, Y))
					{
						InventoryComponent->Backpack_Server_AddToStackAt(TheStackableItem, X, Y);
						return true;
					}
				}

				if (InventoryComponent->Backpack_CanPutItemTo(ItemWidget->GetItem(), X, Y))
				{
					InventoryComponent->Backpack_Server_PutItemTo(ItemWidget->GetItem(), X, Y);
				}

				return true;
			}
		}
	}

	return false;
}




// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

void UInventoryBackpackWidget::SetBackpackSize(FIntPoint InventorySize)
{
	for (UUserWidget* Cell : CellWidgets)
	{
		if (IsValid(Cell))
		{
			Cell->RemoveFromParent();
		}
	}
	CellWidgets.Reset();

	UCanvasPanel* Canvas = GetCanvasPanel();
	if (!Canvas || !CellWidgetClass)
	{
		return;
	}

	for (int i = 0; i < InventorySize.X; ++i)
	{
		for (int j = 0; j < InventorySize.Y; ++j)
		{
			UUserWidget* CellWidget = CreateWidget<UUserWidget>(GetGameInstance(), CellWidgetClass.Get());
			if (!CellWidget)
			{
				continue;
			}
			UCanvasPanelSlot* CanvasPanelSlot = Canvas->AddChildToCanvas(CellWidget);
			CanvasPanelSlot->SetZOrder(-1);
			CanvasPanelSlot->SetSize(FVector2D(UInventoryUI::CELL_SIZE_PIXELS, UInventoryUI::CELL_SIZE_PIXELS));
			CanvasPanelSlot->SetPosition(FVector2D(UInventoryUI::CELL_SIZE_PIXELS * i, UInventoryUI::CELL_SIZE_PIXELS * j));

			CellWidgets.Add(CellWidget);
		}
	}
}

void UInventoryBackpackWidget::AddItemWidget(UItemWidget* ItemWidget, FIntPoint Position)
{
	if (!IsValid(ItemWidget))
	{
		return;
	}

	ItemWidget->RemoveFromParent();
	GetCanvasPanel()->AddChildToCanvas(ItemWidget);
	ItemWidget->FixIconSize();
	UCanvasPanelSlot* CanvasPanelSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(ItemWidget);
	CanvasPanelSlot->SetPosition(FVector2D(UInventoryUI::CELL_SIZE_PIXELS * Position.X, UInventoryUI::CELL_SIZE_PIXELS * Position.Y));
}

void UInventoryBackpackWidget::ClearItemWidgets()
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
