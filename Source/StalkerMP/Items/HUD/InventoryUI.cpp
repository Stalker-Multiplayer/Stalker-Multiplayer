#include "InventoryUI.h"

#include "DeadBodyInventoryUI.h"
#include "InventoryBackpackWidget.h"
#include "InventorySlotWidget.h"
#include "ItemWidget.h"
#include "PickableItemsWidget.h"
#include "StalkerMP/Items/ArmorItem.h"
#include "StalkerMP/Items/BaseWeaponItem.h"
#include "StalkerMP/Items/DeadBodyBackpack.h"
#include "StalkerMP/Items/InventoryComponent.h"
#include "Blueprint/DragDropOperation.h"
#include "Components/SphereComponent.h"

void UInventoryUI::SetInventoryComponent(UInventoryComponent* Inventory, USphereComponent* Sphere)
{
	InventoryComponent = Inventory;
	PickupSphere = Sphere;
}

void UInventoryUI::NativeConstruct()
{
	Super::NativeConstruct();
	if (!IsValid(InventoryComponent))
	{
		return;
	}

	GetInventoryBackpackWidget()->SetInventoryComponent(InventoryComponent);
	GetInventoryBackpackWidget()->SetBackpackSize(InventoryComponent->GetBackpackSize());
	GetArmorInventorySlotWidget()->SetInventoryComponent(InventoryComponent);
	GetWeapon1InventorySlotWidget()->SetInventoryComponent(InventoryComponent);
	GetWeapon2InventorySlotWidget()->SetInventoryComponent(InventoryComponent);

	InventoryComponent->OnContentsChanged.AddUObject(this, &UInventoryUI::RefreshItems);
	if (IsValid(PickupSphere))
	{
		PickupSphere->OnComponentBeginOverlap.AddUniqueDynamic(this, &UInventoryUI::OnPickupBegin);
		PickupSphere->OnComponentEndOverlap.AddUniqueDynamic(this, &UInventoryUI::OnPickupEnd);
	}
	SetDeadBodyBackpack(nullptr);
}

void UInventoryUI::NativeDestruct()
{
	UnbindContainer();
	if (IsValid(InventoryComponent))
	{
		InventoryComponent->OnContentsChanged.RemoveAll(this);
	}
	if (IsValid(PickupSphere))
	{
		PickupSphere->OnComponentBeginOverlap.RemoveDynamic(this, &UInventoryUI::OnPickupBegin);
		PickupSphere->OnComponentEndOverlap.RemoveDynamic(this, &UInventoryUI::OnPickupEnd);
	}
	for (auto& Pair : ItemWidgets)
	{
		if (IsValid(Pair.Key))
		{
			Pair.Key->OnEndPlay.RemoveDynamic(this, &UInventoryUI::OnItemEndPlay);
		}
		Pair.Value->SetItem(nullptr);
		Pair.Value->RemoveFromParent();
	}
	ItemWidgets.Reset();
	Super::NativeDestruct();
}

bool UInventoryUI::NativeOnDrop(const FGeometry& Geometry, const FDragDropEvent& Event, UDragDropOperation* Operation)
{
	UItemWidget* Widget = Operation ? Cast<UItemWidget>(Operation->Payload) : nullptr;
	if (!Widget || !InventoryComponent)
	{
		return false;
	}
	if (ABaseItem* Item = Widget->GetItem(); IsValid(Item) && InventoryComponent->GetContents().Contains(Item))
	{
		InventoryComponent->Server_DropItem(Item);
	}
	return true;
}

void UInventoryUI::OnPickupBegin(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* Component,
	int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep)
{
	if (!DeadBodyBackpack && Cast<ABaseItem>(Other))
	{
		RefreshItems();
	}
}

void UInventoryUI::OnPickupEnd(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* Component, int32 BodyIndex)
{
	if (!DeadBodyBackpack && Cast<ABaseItem>(Other))
	{
		RefreshItems();
	}
}

void UInventoryUI::OnItemEndPlay(AActor* Actor, EEndPlayReason::Type Reason)
{
	TObjectPtr<UItemWidget> Widget;
	if (ItemWidgets.RemoveAndCopyValue(Cast<ABaseItem>(Actor), Widget) && IsValid(Widget))
	{
		Widget->SetItem(nullptr);
		Widget->RemoveFromParent();
	}
}

void UInventoryUI::OnContainerEndPlay(AActor* Actor, EEndPlayReason::Type Reason)
{
	SetDeadBodyBackpack(nullptr);
}

void UInventoryUI::UnbindContainer()
{
	if (IsValid(DeadBodyBackpack))
	{
		DeadBodyBackpack->OnContentsChanged.RemoveAll(this);
		DeadBodyBackpack->OnEndPlay.RemoveDynamic(this, &UInventoryUI::OnContainerEndPlay);
	}
	DeadBodyBackpack = nullptr;
}

void UInventoryUI::SetDeadBodyBackpack(ADeadBodyBackpack* Container)
{
	UnbindContainer();
	if (IsValid(Container))
	{
		DeadBodyBackpack = Container;
		Container->OnContentsChanged.AddUObject(this, &UInventoryUI::RefreshItems);
		Container->OnEndPlay.AddUniqueDynamic(this, &UInventoryUI::OnContainerEndPlay);
	}
	GetPickableItemsWidget()->SetVisibility(DeadBodyBackpack ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	GetDeadBodyInventoryUI()->SetVisibility(DeadBodyBackpack ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	RefreshItems();
}

void UInventoryUI::RefreshItems()
{
	if (!IsValid(InventoryComponent))
	{
		return;
	}

	// Different actor channels can briefly show the same item in two places. Local
	// ownership wins, and a later update from either channel converges to the same view.
	TSet<ABaseItem*> Visible;
	auto WidgetFor = [this, &Visible](ABaseItem* Item) -> UItemWidget*
	{
		if (!IsValid(Item) || Visible.Contains(Item) || !Item->GetItemWidgetClass())
		{
			return nullptr;
		}
		Visible.Add(Item);
		if (TObjectPtr<UItemWidget>* Existing = ItemWidgets.Find(Item))
		{
			return Existing->Get();
		}
		UItemWidget* Widget = CreateWidget<UItemWidget>(this, Item->GetItemWidgetClass());
		if (Widget)
		{
			ItemWidgets.Add(Item, Widget);
			Item->OnEndPlay.AddUniqueDynamic(this, &UInventoryUI::OnItemEndPlay);
			Widget->SetItem(Item);
		}
		return Widget;
	};
	auto ShowContents = [&WidgetFor](const FInventoryContents& Contents, UInventoryBackpackWidget* Grid,
		UInventorySlotWidget* Armor, UInventorySlotWidget* First, UInventorySlotWidget* Second)
	{
		for (const FBackpackEntry& Entry : Contents.Backpack)
		{
			Grid->AddItemWidget(WidgetFor(Entry.Item.Get()), Entry.Position);
		}
		Armor->AddItemWidget(WidgetFor(Contents.Armor.Get()));
		First->AddItemWidget(WidgetFor(Contents.Weapon1.Get()));
		Second->AddItemWidget(WidgetFor(Contents.Weapon2.Get()));
	};

	ShowContents(InventoryComponent->GetContents(), GetInventoryBackpackWidget(), GetArmorInventorySlotWidget(),
		GetWeapon1InventorySlotWidget(), GetWeapon2InventorySlotWidget());
	if (IsValid(DeadBodyBackpack))
	{
		UDeadBodyInventoryUI* View = GetDeadBodyInventoryUI();
		View->GetInventoryBackpackWidget()->SetBackpackSize(DeadBodyBackpack->GetBackpackSize());
		ShowContents(DeadBodyBackpack->GetContents(), View->GetInventoryBackpackWidget(), View->GetArmorInventorySlotWidget(),
			View->GetWeapon1InventorySlotWidget(), View->GetWeapon2InventorySlotWidget());
	}
	else if (IsValid(PickupSphere))
	{
		TArray<AActor*> Overlapping;
		PickupSphere->GetOverlappingActors(Overlapping, ABaseItem::StaticClass());
		for (AActor* Actor : Overlapping)
		{
			ABaseItem* Item = Cast<ABaseItem>(Actor);
			if (IsValid(Item) && Item->GetCanBePickedUp())
			{
				if (UItemWidget* Widget = WidgetFor(Item))
				{
					GetPickableItemsWidget()->OnPickableItemAppeared(Widget);
				}
			}
		}
	}

	for (auto It = ItemWidgets.CreateIterator(); It; ++It)
	{
		if (!Visible.Contains(It.Key().Get()))
		{
			if (IsValid(It.Key()))
			{
				It.Key()->OnEndPlay.RemoveDynamic(this, &UInventoryUI::OnItemEndPlay);
			}
			It.Value()->SetItem(nullptr);
			It.Value()->RemoveFromParent();
			It.RemoveCurrent();
		}
	}
}
