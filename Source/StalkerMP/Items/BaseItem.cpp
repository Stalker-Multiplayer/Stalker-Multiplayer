// Fill out your copyright notice in the Description page of Project Settings.

#include "BaseItem.h"

#include "StalkerMP/Items/InventoryComponent.h"
#include "StalkerMP/Items/HUD/InventoryUI.h"
#include "StalkerMP/Items/HUD/ItemWidget.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"

#include "Engine/World.h"
#include "Net/UnrealNetwork.h"



// ------------------------------------------------------------------------- Engine override --------------------------------------------------------------------------

ABaseItem::ABaseItem()
{
	SetNetCullDistanceSquared(2500000000.0f);

	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.bAllowTickOnDedicatedServer = false;

	bReplicates = true;
	//bReplicateMovement = true;
}

void ABaseItem::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority() && EndPlayReason == EEndPlayReason::Destroyed && IsValid(PlayerCharacter))
	{
		PlayerCharacter->CancelItemUse(this);
	}
	// Destruction of the item and the inventory's drop RPC use different actor channels.
	RemoveItemWidget();
	Super::EndPlay(EndPlayReason);
}

void ABaseItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ABaseItem, InventoryComponent);
	DOREPLIFETIME(ABaseItem, PlayerCharacter);
	DOREPLIFETIME(ABaseItem, CanBePickedUp);
}




// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

FText ABaseItem::GetItemDetails() const
{
	FFormatNamedArguments Args;
	AddItemDetailArguments(Args);
	return Args.Num() ? FText::Format(ItemDetails, Args) : ItemDetails;
}

void ABaseItem::CreateItemWidget(UInventoryUI* InventoryUI)
{
	if (!InventoryUI || !ItemWidgetClass || HasWidgetFor(InventoryUI))
	{
		return;
	}

	RemoveItemWidget();
	ItemWidget = CreateWidget<UItemWidget>(InventoryUI, ItemWidgetClass.Get());
	if (ItemWidget)
	{
		ItemWidgetOwner = InventoryUI;
		InventoryUI->OnDetached.AddUObject(this, &ABaseItem::RemoveItemWidget);
		ItemWidget->SetItem(this);
	}
}

bool ABaseItem::HasWidgetFor(const UInventoryUI* UI) const
{
	return IsValid(UI) && IsValid(ItemWidget) && ItemWidgetOwner.Get() == UI;
}

void ABaseItem::RemoveItemWidget()
{
	if (UInventoryUI* UI = ItemWidgetOwner.Get())
	{
		UI->OnDetached.RemoveAll(this);
	}
	ItemWidgetOwner.Reset();
	InventoryComponentForPickup = nullptr;
	if (IsValid(ItemWidget))
	{
		ItemWidget->SetItem(nullptr);
		ItemWidget->RemoveFromParent();
	}
	ItemWidget = nullptr;
}

void ABaseItem::SetPlayerCharacter(APlayerCharacter* ThePlayerCharacter)
{
	if (HasAuthority() && IsValid(PlayerCharacter) && PlayerCharacter != ThePlayerCharacter)
	{
		PlayerCharacter->CancelItemUse(this);
	}
	PlayerCharacter = ThePlayerCharacter;
}

void ABaseItem::SetInventoryComponent(UInventoryComponent* TheInventoryComponent)
{
	if (InventoryComponent != TheInventoryComponent)
	{
		InventoryComponent = TheInventoryComponent;
		++InventoryRevision;
	}
}

void ABaseItem::Server_Use_Implementation()
{
	if (CanBeUsed && IsValid(PlayerCharacter) && !PlayerCharacter->GetIsDead()
		&& GetOwner() == PlayerCharacter && IsValid(InventoryComponent))
	{
		if (LongUseTime > 0)
		{
			FActionDelegate BeforeLongActionDelegate;
			BeforeLongActionDelegate.BindUFunction(this, FName("BeforeUse"));
			FActionDelegate AfterLongActionDelegate;
			AfterLongActionDelegate.BindUObject(this, &ABaseItem::FinishUse,
				TWeakObjectPtr<APlayerCharacter>(PlayerCharacter), InventoryRevision);
			PlayerCharacter->DoLongAction(LongUseTime, BeforeLongActionDelegate, AfterLongActionDelegate, UseSound, AfterUseSound);
		}
		else
		{
			BeforeUse();
			AfterUse();
		}
	}
}

bool ABaseItem::Server_Use_Validate()
{
	return true;
}

void ABaseItem::BeforeUse()
{
	// do nothing
}

void ABaseItem::FinishUse(TWeakObjectPtr<APlayerCharacter> OriginalUser, uint32 OriginalRevision)
{
	// A delayed action can finish after the item was dropped and picked up by someone else.
	if (HasAuthority() && OriginalRevision == InventoryRevision && OriginalUser.IsValid()
		&& OriginalUser.Get() == PlayerCharacter && GetOwner() == PlayerCharacter
		&& !PlayerCharacter->GetIsDead() && IsValid(InventoryComponent))
	{
		AfterUse();
	}
}

void ABaseItem::AfterUse()
{
	InventoryComponent->Server_OnItemUsed_Implementation(this);
}

void ABaseItem::Pickup()
{
	if (InventoryComponentForPickup)
	{
		InventoryComponentForPickup->Server_PickupItem(this);
	}
}

void ABaseItem::Multicast_SetPosition_Implementation(FVector NewLocation, FRotator NewRotation)
{
	SetActorLocationAndRotation(NewLocation, NewRotation, false, nullptr, ETeleportType::ResetPhysics);
}

void ABaseItem::OnPossess()
{}

void ABaseItem::SetPickable(bool IsPickable)
{
	CanBePickedUp = IsPickable;
	if (HasAuthority())
	{
		OnRep_CanBePickedUp();
	}
}

void ABaseItem::OnRep_CanBePickedUp()
{}
