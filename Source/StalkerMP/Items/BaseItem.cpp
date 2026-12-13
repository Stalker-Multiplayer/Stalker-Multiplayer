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
	if (ItemWidget || !InventoryUI || !ItemWidgetClass)
	{
		return;
	}

	ItemWidget = CreateWidget<UItemWidget>(InventoryUI, ItemWidgetClass.Get());
	if (ItemWidget)
	{
		ItemWidget->SetItem(this);
	}
}

void ABaseItem::RemoveItemWidget()
{
	if (ItemWidget)
	{
		ItemWidget->RemoveFromParent();
		ItemWidget = nullptr;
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
			AfterLongActionDelegate.BindUObject(this, &ABaseItem::FinishUse, TWeakObjectPtr<APlayerCharacter>(PlayerCharacter));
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

void ABaseItem::FinishUse(TWeakObjectPtr<APlayerCharacter> OriginalUser)
{
	// A delayed action can finish after the item was dropped and picked up by someone else.
	if (OriginalUser.IsValid() && OriginalUser.Get() == PlayerCharacter && GetOwner() == PlayerCharacter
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
