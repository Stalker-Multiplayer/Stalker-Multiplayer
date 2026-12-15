// Fill out your copyright notice in the Description page of Project Settings.

#include "PickableItemsWidget.h"

#include "StalkerMP/Items/HUD/ItemWidget.h"

#include "Components/PanelWidget.h"


void UPickableItemsWidget::OnPickableItemAppeared(UItemWidget* ItemWidget)
{
	UPanelWidget* Panel = GetPickableItemsBox();
	if (Panel && IsValid(ItemWidget) && ItemWidget->GetParent() != Panel)
	{
		ItemWidget->RemoveFromParent();
		Panel->AddChild(ItemWidget);
		ItemWidget->FixIconSize();
	}
}
