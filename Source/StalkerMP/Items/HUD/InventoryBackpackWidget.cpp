// Fill out your copyright notice in the Description page of Project Settings.

#include "InventoryBackpackWidget.h"

#include "StalkerMP/Items/BaseItem.h"
#include "StalkerMP/Items/HUD/InventoryUI.h"
#include "StalkerMP/Items/HUD/ItemWidget.h"
#include "StalkerMP/Items/HUD/ItemDragWidget.h"
#include "StalkerMP/Items/InventoryComponent.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanelSlot.h"
#include "Blueprint/DragDropOperation.h"
#include "Components/CanvasPanel.h"




// ------------------------------------------------------------------------- Engine override --------------------------------------------------------------------------

bool UInventoryBackpackWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	UItemWidget* Widget = InOperation ? Cast<UItemWidget>(InOperation->Payload) : nullptr;
	UItemDragWidget* Drag = InOperation ? Cast<UItemDragWidget>(InOperation->DefaultDragVisual) : nullptr;
	if (!InventoryComponent || !Drag || !Widget || !IsValid(Widget->GetItem()))
	{
		return false;
	}

	const FVector2D Offset = InGeometry.AbsoluteToLocal(InDragDropEvent.GetScreenSpacePosition()) - Drag->DragOffset;
	const FIntPoint Cell(FMath::RoundToInt(Offset.X / UInventoryUI::CELL_SIZE_PIXELS),
		FMath::RoundToInt(Offset.Y / UInventoryUI::CELL_SIZE_PIXELS));
	InventoryComponent->Server_MoveItem(Widget->GetItem(), ESlotType::ST_None, Cell);
	return true;
}

void UInventoryBackpackWidget::SetBackpackSize(FIntPoint InventorySize)
{
	if (GridSize == InventorySize && !CellWidgets.IsEmpty())
	{
		return;
	}
	GridSize = InventorySize;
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
			UUserWidget* CellWidget = CreateWidget<UUserWidget>(this, CellWidgetClass.Get());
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

	UCanvasPanel* Canvas = GetCanvasPanel();
	if (!Canvas)
	{
		return;
	}
	if (ItemWidget->GetParent() != Canvas)
	{
		ItemWidget->RemoveFromParent();
		Canvas->AddChildToCanvas(ItemWidget);
		ItemWidget->FixIconSize();
	}
	if (UCanvasPanelSlot* SlotInGrid = UWidgetLayoutLibrary::SlotAsCanvasSlot(ItemWidget))
	{
		SlotInGrid->SetPosition(FVector2D(UInventoryUI::CELL_SIZE_PIXELS * Position.X, UInventoryUI::CELL_SIZE_PIXELS * Position.Y));
	}
}
