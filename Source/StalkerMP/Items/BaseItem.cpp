// Fill out your copyright notice in the Description page of Project Settings.

#include "BaseItem.h"

#include "StalkerMP/Items/InventoryComponent.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"

#include "Engine/World.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"



// ------------------------------------------------------------------------- Engine override --------------------------------------------------------------------------

ABaseItem::ABaseItem()
{
	SetNetCullDistanceSquared(2500000000.0f);

	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.bAllowTickOnDedicatedServer = false;

	bReplicates = true;
	bNetUseOwnerRelevancy = true;
	SetReplicateMovement(true);
}

void ABaseItem::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority() && EndPlayReason == EEndPlayReason::Destroyed && IsValid(PlayerCharacter))
	{
		PlayerCharacter->CancelItemUse(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ABaseItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABaseItem, CanBePickedUp, Params);
}




// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

FText ABaseItem::GetItemDetails() const
{
	FFormatNamedArguments Args;
	AddItemDetailArguments(Args);
	return Args.Num() ? FText::Format(ItemDetails, Args) : ItemDetails;
}

void ABaseItem::SetHolder(AActor* NewOwner)
{
	check(HasAuthority());
	if (GetOwner() != NewOwner)
	{
		++InventoryRevision;
		SetOwner(NewOwner);
		RefreshHolder();
	}
	// A client can receive collision state before it resolves the owner reference.
	CanBePickedUp = GetOwner() == nullptr;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABaseItem, CanBePickedUp, this);
	SetActorHiddenInGame(!CanBePickedUp);
	OnRep_CanBePickedUp();
	ForceNetUpdate();
}

void ABaseItem::OnRep_Owner()
{
	Super::OnRep_Owner();
	RefreshHolder();
}

void ABaseItem::RefreshHolder()
{
	APlayerCharacter* Holder = Cast<APlayerCharacter>(GetOwner());
	InventoryComponent = Holder ? Holder->GetInventory() : nullptr;
	SetPlayerCharacter(Holder);
}

void ABaseItem::SetPlayerCharacter(APlayerCharacter* ThePlayerCharacter)
{
	if (HasAuthority() && IsValid(PlayerCharacter) && PlayerCharacter != ThePlayerCharacter)
	{
		PlayerCharacter->CancelItemUse(this);
	}
	PlayerCharacter = ThePlayerCharacter;
}

void ABaseItem::Server_Use_Implementation()
{
	if (CanBeUsed && IsValid(PlayerCharacter) && !PlayerCharacter->GetIsDead()
		&& IsValid(InventoryComponent) && InventoryComponent->OwnsItem(this))
	{
		if (LongUseTime > 0)
		{
			PlayerCharacter->DoLongAction(LongUseTime, FSimpleDelegate::CreateUObject(this, &ABaseItem::FinishUse,
				TWeakObjectPtr<APlayerCharacter>(PlayerCharacter), InventoryRevision), UseSound, AfterUseSound);
		}
		else
		{
			AfterUse();
		}
	}
}

void ABaseItem::FinishUse(TWeakObjectPtr<APlayerCharacter> OriginalUser, uint32 OriginalRevision)
{
	// A delayed action can finish after the item was dropped and picked up by someone else.
	if (HasAuthority() && OriginalRevision == InventoryRevision && OriginalUser.IsValid()
		&& OriginalUser.Get() == PlayerCharacter && !PlayerCharacter->GetIsDead()
		&& IsValid(InventoryComponent) && InventoryComponent->OwnsItem(this))
	{
		AfterUse();
	}
}

void ABaseItem::AfterUse()
{
	if (IsValid(InventoryComponent))
	{
		InventoryComponent->OnItemUsed(this);
	}
}

void ABaseItem::OnRep_CanBePickedUp()
{
}
