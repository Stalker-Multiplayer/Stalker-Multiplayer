// Fill out your copyright notice in the Description page of Project Settings.

#include "InventoryComponent.h"

#include "StalkerMP/Items/HUD/InventoryUI.h"
#include "StalkerMP/Items/HUD/ItemWidget.h"
#include "StalkerMP/Items/DeadBodyBackpack.h"
#include "StalkerMP/Items/BaseItem.h"
#include "StalkerMP/Items/BaseStackableItem.h"
#include "StalkerMP/Items/BaseWeaponItem.h"
#include "StalkerMP/Items/ArmorItem.h"
#include "StalkerMP/Items/FirearmWeaponItem.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"

#include "Kismet/GameplayStatics.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"



FOnItemPickedUpDelegate UInventoryComponent::OnItemPickedUpDelegate = FOnItemPickedUpDelegate();
FOnItemDroppedDelegate UInventoryComponent::OnItemDroppedDelegate = FOnItemDroppedDelegate();

// ------------------------------------------------------------------------- Engine override --------------------------------------------------------------------------

UInventoryComponent::UInventoryComponent()
{
	SetIsReplicatedByDefault(true);
}

void UInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(UInventoryComponent, AllItems, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UInventoryComponent, ItemsInBackpack, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UInventoryComponent, ArmorItem, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UInventoryComponent, WeaponItem, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UInventoryComponent, WeaponSlot1Item, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UInventoryComponent, WeaponSlot2Item, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UInventoryComponent, WeaponSlot3Item, COND_OwnerOnly);
}

void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetOwner()->HasAuthority() && WeaponSlot3ItemClass)
	{
		FActorSpawnParameters SpawnInfo = FActorSpawnParameters();
		SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		WeaponSlot3Item = GetWorld()->SpawnActor<ABaseWeaponItem>(WeaponSlot3ItemClass, GetComponentTransform(), SpawnInfo);
		if (WeaponSlot3Item)
		{
			WeaponSlot3Item->SetActorHiddenInGame(true);
			AddItemIfNeeded(WeaponSlot3Item);
		}
	}
}




// ------------------------------------------------------------------------- General --------------------------------------------------------------------------

void UInventoryComponent::SetPlayerCharacter(APlayerCharacter* ThePlayerCharacter)
{
	PlayerCharacter = ThePlayerCharacter;

	if (GetOwner()->HasAuthority())
	{
		for (ABaseItem* Item : AllItems)
		{
			if (IsValid(Item))
			{
				Item->SetPlayerCharacter(PlayerCharacter);
			}
		}
	}
}

void UInventoryComponent::AddItemIfNeeded(ABaseItem* Item)
{
	if (!AllItems.Contains(Item))
	{
		AllItems.Add(Item);
		Item->SetOwner(GetOwner());
		Item->SetInventoryComponent(this);
		Item->SetPlayerCharacter(PlayerCharacter);
		Item->SetPickable(false);
		OnItemPickedUpDelegate.Broadcast(Item);

		if (PlayerCharacter && PlayerCharacter->GetController())
		{
			PlayerCharacter->Multicast_PlaySound(PickupSound);
			Client_OnItemPickedUp(Item);
		}
	}
}

static bool IsWorldPickup(const ABaseItem* Item)
{
	return IsValid(Item) && Item->GetCanBePickedUp() && !Item->GetOwner();
}

void UInventoryComponent::ShowPickupItem(ABaseItem* Item)
{
	// Overlap, owner and slot updates may arrive in different orders.
	if (InventoryUI && PlayerCharacter && PlayerCharacter->IsLocallyControlled() && IsWorldPickup(Item))
	{
		Item->CreateItemWidget(InventoryUI);
		if (Item->GetItemWidget())
		{
			Item->SetInventoryComponentForPickup(this);
			InventoryUI->OnPickableItemAppeared(Item->GetItemWidget());
		}
	}
}

void UInventoryComponent::OnItemBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult &SweepResult)
{
	if (ABaseItem* Item = Cast<ABaseItem>(OtherActor); IsWorldPickup(Item))
	{
		ItemsAvailableForPickup.AddUnique(Item);
		ShowPickupItem(Item);
	}
}

void UInventoryComponent::OnItemEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (ABaseItem* Item = Cast<ABaseItem>(OtherActor))
	{
		if (ItemsAvailableForPickup.Remove(Item) && Item->HasWidgetFor(InventoryUI))
		{
			InventoryUI->OnPickableItemGone(Item->GetItemWidget());
			Item->SetInventoryComponentForPickup(nullptr);
			if (Item->GetOwner() != GetOwner() && !AllItems.Contains(Item))
			{
				Item->RemoveItemWidget();
			}
		}
	}
}

void UInventoryComponent::UpdateItemsLocation(FVector Location)
{
	for (ABaseItem* Item : AllItems)
	{
		if (IsValid(Item) && !Item->GetAttachParentActor())
		{
			Item->SetActorLocation(Location);
		}
	}
}

bool UInventoryComponent::OwnsItem(ABaseItem* Item) const
{
	return IsValid(GetOwner()) && GetOwner()->HasAuthority() && IsValid(Item) && !Item->IsActorBeingDestroyed()
		&& Item->GetInventoryComponent() == this && (!Item->GetOwner() || Item->GetOwner() == GetOwner());
}

bool UInventoryComponent::CanMoveItem(ABaseItem* Item) const
{
	if (!IsValid(PlayerCharacter) || PlayerCharacter != GetOwner() || PlayerCharacter->GetIsDead() || !PlayerCharacter->HasAuthority()
		|| !IsValid(Item) || Item->IsActorBeingDestroyed())
	{
		return false;
	}

	if (Item->GetOwner() == GetOwner())
	{
		return true;
	}

	// Corpse contents can outlive their original character and inventory component.
	// ActionSphere radius is 180 cm; allow a modest latency/capsule margin.
	const float PickupReachSquared = FMath::Square(260.0f);
	if (ADeadBodyBackpack* Backpack = Item->GetDeadBodyBackpack())
	{
		return IsValid(Backpack) && !Backpack->IsActorBeingDestroyed()
			&& FVector::DistSquared(PlayerCharacter->GetActorLocation(), Backpack->GetActorLocation()) <= PickupReachSquared;
	}

	return !Item->GetOwner() && Item->GetCanBePickedUp()
		&& FVector::DistSquared(PlayerCharacter->GetActorLocation(), Item->GetActorLocation()) <= PickupReachSquared;
}

bool UInventoryComponent::CanPickupItem(ABaseItem* Item)
{
	if (!IsValid(Item))
	{
		return false;
	}

	if ((!ArmorItem && Cast<AArmorItem>(Item))
		|| ((!WeaponSlot1Item || !WeaponSlot2Item) && Cast<ABaseWeaponItem>(Item)))
	{
		return true;
	}

	if (ABaseStackableItem* TheStackableItem = Cast<ABaseStackableItem>(Item)) {
		if (Backpack_CanAddToExistingStacks(TheStackableItem))
		{
			return true;
		}
	}

	FIntPoint PlaceToPutItemTo = Backpack_FindPlaceToPutItemTo(Item);

	return (PlaceToPutItemTo.X != -1 && PlaceToPutItemTo.Y != -1);
}

void UInventoryComponent::FillDeadBodyBackpack(ADeadBodyBackpack* DeadBodyBackpack)
{
	if (!IsValid(DeadBodyBackpack))
	{
		return;
	}

	for (ABaseItem* Item : AllItems)
	{
		DeadBodyBackpack->AddItem(Item);
	}

	DeadBodyBackpack->SetBackpackSize(BackpackSize);
	for (FBackpackItemWrapper BackpackItemWrapper : ItemsInBackpack)
	{
		DeadBodyBackpack->AddItemToBackpack(BackpackItemWrapper.Item, BackpackItemWrapper.InventoryPosition);
		if (ABaseStackableItem* StackableItem = Cast<ABaseStackableItem>(BackpackItemWrapper.Item)) {
			StackableItem->Multicast_ForceUpdateStackSize(StackableItem->GetStackSize());
		}
	}

	if (ArmorItem)
	{
		DeadBodyBackpack->SetArmorItem(ArmorItem);
	}
	if (WeaponSlot1Item)
	{
		DeadBodyBackpack->SetWeaponSlot1Item(WeaponSlot1Item);
	}
	if (WeaponSlot2Item)
	{
		DeadBodyBackpack->SetWeaponSlot2Item(WeaponSlot2Item);
	}
}

void UInventoryComponent::Server_PickupItem_Implementation(ABaseItem* Item)
{
	if (!CanMoveItem(Item))
	{
		return;
	}

	if (AArmorItem* TheArmorItem = Cast<AArmorItem>(Item)) {
		if (!ArmorItem)
		{
			Armor_Server_PutItem(TheArmorItem);
			return;
		}
	}

	if (ABaseWeaponItem* TheWeaponItem = Cast<ABaseWeaponItem>(Item)) {
		if (!WeaponSlot1Item)
		{
			Weapon1_Server_PutItem(TheWeaponItem);
			return;
		}
		if (!WeaponSlot2Item)
		{
			Weapon2_Server_PutItem(TheWeaponItem);
			return;
		}
	}

	if (ABaseStackableItem* TheStackableItem = Cast<ABaseStackableItem>(Item)) {
		if (Backpack_CanAddToExistingStacks(TheStackableItem))
		{
			Backpack_Server_AddToExistingStacks(TheStackableItem);
			if (!IsValid(TheStackableItem) || TheStackableItem->IsStackEmpty())
			{
				return;
			}
		}
	}

	FIntPoint PlaceToPutItemTo = Backpack_FindPlaceToPutItemTo(Item);
	if (PlaceToPutItemTo.X != -1 && PlaceToPutItemTo.Y != -1)
	{
		Backpack_Server_PutItemTo(Item, PlaceToPutItemTo.X, PlaceToPutItemTo.Y);
	}
}

bool UInventoryComponent::Server_PickupItem_Validate(ABaseItem* Item)
{
	return true;
}

void UInventoryComponent::Server_DropItem_Implementation(ABaseItem* Item)
{
	if (!OwnsItem(Item) || !IsValid(PlayerCharacter) || PlayerCharacter->GetIsDead())
	{
		return;
	}

	RemoveFromPreviousSlot(Item, false);
	AllItems.Remove(Item);
	Client_OnItemDropped(Item);
	PlayerCharacter->Multicast_PlaySound(DropSound);

	FTransform ItemSpawnTransformOffset = Item->GetSpawnTransformOffset();

	FVector NewLocation = PlayerCharacter->GetActorLocation();
	NewLocation += ItemSpawnTransformOffset.GetLocation();
	NewLocation.Z -= PlayerCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	FRotator NewRotation = PlayerCharacter->GetActorRotation();
	NewRotation += ItemSpawnTransformOffset.GetRotation().Rotator();
	NewRotation.Yaw += 90;

	Item->SetPlayerCharacter(nullptr);
	Item->SetInventoryComponent(nullptr);
	Item->SetOwner(nullptr);
	Item->SetActorHiddenInGame(false);
	Item->Multicast_SetPosition(NewLocation, NewRotation);
	Item->SetPickable(true);

	if (ABaseStackableItem* StackableItem = Cast<ABaseStackableItem>(Item)) {
		StackableItem->Multicast_ForceUpdateStackSize(StackableItem->GetStackSize());
	}

	OnItemDroppedDelegate.Broadcast(Item);
}

bool UInventoryComponent::Server_DropItem_Validate(ABaseItem* Item)
{
	return true;
}


// ------------------------------------------------------------------------- Slots --------------------------------------------------------------------------

void UInventoryComponent::RemoveFromPreviousSlot(ABaseItem* Item, bool UpdateOnlySlot)
{
	if (ADeadBodyBackpack* Backpack = Item->GetDeadBodyBackpack())
	{
		if (IsValid(Backpack))
		{
			Backpack->Multicast_RemoveItem(Item);
		}
		Item->SetDeadBodyBackpack(nullptr);
	}

	UInventoryComponent* PreviousInventory = Item->GetInventoryComponent();
	if (PreviousInventory != this)
	{
		if (IsValid(PreviousInventory))
		{
			PreviousInventory->Server_RemoveFromInventory(Item);
		}
		return;
	}

	const bool UpdateLocalUI = GetOwner()->HasAuthority() && GetOwner()->GetNetMode() != NM_DedicatedServer;
	const bool UpdateCharacter = !UpdateOnlySlot && IsValid(PlayerCharacter);
	const FBackpackItemWrapper Wrapper = Backpack_GetItemWrapper(Item);
	if (Wrapper != EMPTY_BACKPACK_ITEM_WRAPPER)
	{
		ItemsInBackpack.Remove(Wrapper);
		if (UpdateLocalUI)
		{
			OnRep_ItemsInBackpack();
		}
	}

	if (ArmorItem == Item)
	{
		ArmorItem = nullptr;
		if (UpdateCharacter && !PlayerCharacter->GetIsDead())
		{
			PlayerCharacter->SetArmorItem(nullptr);
		}
		if (UpdateLocalUI)
		{
			OnRep_ArmorItem();
		}
	}

	if (WeaponSlot1Item == Item)
	{
		WeaponSlot1Item = nullptr;
		if (UpdateLocalUI)
		{
			OnRep_WeaponSlot1Item();
		}
	}
	else if (WeaponSlot2Item == Item)
	{
		WeaponSlot2Item = nullptr;
		if (UpdateLocalUI)
		{
			OnRep_WeaponSlot2Item();
		}
	}
	else if (WeaponSlot3Item == Item)
	{
		WeaponSlot3Item = nullptr;
	}

	if (UpdateCharacter && WeaponItem == Item)
	{
		ABaseWeaponItem* NextWeapon = WeaponSlot1Item ? WeaponSlot1Item : WeaponSlot2Item;
		if (!NextWeapon)
		{
			NextWeapon = WeaponSlot3Item;
		}
		// The old character must release the looted weapon before its EndPlay runs.
		SetWeaponItem(PlayerCharacter->GetIsDead() ? nullptr : NextWeapon);
	}
}

FBackpackItemWrapper UInventoryComponent::Backpack_GetItemWrapper(ABaseItem* Item)
{
	for (FBackpackItemWrapper ItemInBackpack : ItemsInBackpack)
	{
		if (ItemInBackpack.Item == Item)
		{
			return ItemInBackpack;
		}
	}

	return EMPTY_BACKPACK_ITEM_WRAPPER;
}

FBackpackItemWrapper UInventoryComponent::Backpack_GetItemAt(int X, int Y)
{
	for (FBackpackItemWrapper ItemInBackpack : ItemsInBackpack)
	{
		if (IsValid(ItemInBackpack.Item) && X >= ItemInBackpack.InventoryPosition.X
			&& Y >= ItemInBackpack.InventoryPosition.Y
			&& X < ItemInBackpack.InventoryPosition.X + ItemInBackpack.Item->GetInventorySize().X
			&& Y < ItemInBackpack.InventoryPosition.Y + ItemInBackpack.Item->GetInventorySize().Y)
		{
			return ItemInBackpack;
		}
	}

	return EMPTY_BACKPACK_ITEM_WRAPPER;
}

bool UInventoryComponent::Backpack_CanAddToExistingStacks(ABaseStackableItem* StackableItem)
{
	if (!IsValid(StackableItem) || StackableItem->IsStackEmpty())
	{
		return false;
	}
	for (FBackpackItemWrapper ItemInBackpack : ItemsInBackpack)
	{
		if (ABaseStackableItem* StackableItemInBackpack = Cast<ABaseStackableItem>(ItemInBackpack.Item)) {
			if (StackableItemInBackpack != StackableItem && StackableItemInBackpack->GetClass() == StackableItem->GetClass())
			{
				if (StackableItemInBackpack->GetFreeStackSize() > 0)
				{
					return true;
				}
			}
		}
	}

	return false;
}

bool UInventoryComponent::Backpack_CanAddToStackAt(ABaseStackableItem* StackableItem, int X, int Y)
{
	FBackpackItemWrapper ItemAtPosition = Backpack_GetItemAt(X, Y);

	if (IsValid(StackableItem) && ItemAtPosition != EMPTY_BACKPACK_ITEM_WRAPPER)
	{
		if (ABaseStackableItem* StackableItemInBackpack = Cast<ABaseStackableItem>(ItemAtPosition.Item)) {
			if (StackableItemInBackpack->GetClass() == StackableItem->GetClass() && StackableItemInBackpack != StackableItem)
			{
				if (StackableItemInBackpack->GetFreeStackSize() > 0)
				{
					return true;
				}
			}
		}
	}

	return false;
}

FIntPoint UInventoryComponent::Backpack_FindPlaceToPutItemTo(ABaseItem* Item)
{
	for (int i = 0; i <= BackpackSize.Y - Item->GetInventorySize().Y; ++i)
	{
		for (int j = 0; j <= BackpackSize.X - Item->GetInventorySize().X; ++j)
		{
			if (Backpack_CanPutItemTo(Item, j, i))
			{
				return FIntPoint(j, i);
			}
		}
	}

	return FIntPoint(-1, -1);
}

bool UInventoryComponent::Backpack_CanPutItemTo(ABaseItem* Item, int X, int Y)
{
	if (!IsValid(Item) || X < 0 || Y < 0
		|| X > BackpackSize.X - Item->GetInventorySize().X
		|| Y > BackpackSize.Y - Item->GetInventorySize().Y)
	{
		return false;
	}

	for (FBackpackItemWrapper ItemInBackpack : ItemsInBackpack)
	{
		if (!IsValid(ItemInBackpack.Item) || ItemInBackpack.Item == Item)
		{
			continue;
		}

		FIntPoint L1 = ItemInBackpack.InventoryPosition;
		FIntPoint R1 = ItemInBackpack.InventoryPosition + ItemInBackpack.Item->GetInventorySize() - FIntPoint(1, 1);
		FIntPoint L2 = FIntPoint(X, Y);
		FIntPoint R2 = FIntPoint(X, Y) + Item->GetInventorySize() - FIntPoint(1, 1);

		if (RectanglesOverlap(L1, R1, L2, R2))
		{
			return false;
		}
	}

	return true;
}

void UInventoryComponent::Backpack_Server_PutItemTo_Implementation(ABaseItem* Item, int X, int Y)
{
	if (CanMoveItem(Item) && Backpack_CanPutItemTo(Item, X, Y))
	{
		RemoveFromPreviousSlot(Item, false);
		AddItemIfNeeded(Item);

		FBackpackItemWrapper BackpackItemWrapper;
		BackpackItemWrapper.Item = Item;
		BackpackItemWrapper.InventoryPosition = FIntPoint(X, Y);
		ItemsInBackpack.Add(BackpackItemWrapper);
		if (GetOwner()->GetNetMode() != NM_DedicatedServer)
		{
			OnRep_ItemsInBackpack();
		}

		Item->SetActorHiddenInGame(true);
		PlayerCharacter->Client_PlaySound(ItemMoveSound);
	}
}

bool UInventoryComponent::Backpack_Server_PutItemTo_Validate(ABaseItem* Item, int X, int Y)
{
	return true;
}

void UInventoryComponent::FinishStackTransfer(ABaseStackableItem* Source)
{
	PlayerCharacter->Client_PlaySound(ItemMoveSound);
	if (Source->IsStackEmpty())
	{
		if (Source->GetOwner() != GetOwner())
		{
			PlayerCharacter->Multicast_PlaySound(PickupSound);
		}
		Server_DestroyItem_Implementation(Source);
	}
	else if (Source->GetOwner() != GetOwner())
	{
		// StackSize normally replicates only at spawn and to the owner.
		Source->Multicast_ForceUpdateStackSize(Source->GetStackSize());
	}
}

void UInventoryComponent::Backpack_Server_AddToStackAt_Implementation(ABaseStackableItem* StackableItem, int X, int Y)
{
	if (!CanMoveItem(StackableItem))
	{
		return;
	}

	ABaseStackableItem* Target = Cast<ABaseStackableItem>(Backpack_GetItemAt(X, Y).Item);
	if (Target && Target != StackableItem && Target->GetClass() == StackableItem->GetClass())
	{
		const int Added = Target->AddToStack(StackableItem->GetStackSize());
		if (Added > 0)
		{
			StackableItem->RemoveFromStack(Added);
			FinishStackTransfer(StackableItem);
		}
	}
}

bool UInventoryComponent::Backpack_Server_AddToStackAt_Validate(ABaseStackableItem* StackableItem, int X, int Y)
{
	return true;
}

void UInventoryComponent::Backpack_Server_AddToExistingStacks_Implementation(ABaseStackableItem* StackableItem)
{
	if (!CanMoveItem(StackableItem))
	{
		return;
	}

	TArray<ABaseStackableItem*> ItemsOfType;
	Backpack_GetStackableItemsOfType(StackableItem->GetClass(), ItemsOfType);

	const int InitialSize = StackableItem->GetStackSize();
	// Fill the largest stacks first.
	for (int i = ItemsOfType.Num() - 1; i >= 0 && !StackableItem->IsStackEmpty(); --i)
	{
		if (ItemsOfType[i] != StackableItem)
		{
			const int Added = ItemsOfType[i]->AddToStack(StackableItem->GetStackSize());
			StackableItem->RemoveFromStack(Added);
		}
	}

	if (StackableItem->GetStackSize() != InitialSize)
	{
		FinishStackTransfer(StackableItem);
	}
}

bool UInventoryComponent::Backpack_Server_AddToExistingStacks_Validate(ABaseStackableItem* StackabeItem)
{
	return true;
}

void UInventoryComponent::Backpack_Server_RemoveFromExistingStacks_Implementation(TSubclassOf<ABaseStackableItem> StackableItemClass, int RemoveAmount)
{
	if (RemoveAmount <= 0 || !StackableItemClass || !IsValid(PlayerCharacter) || PlayerCharacter->GetIsDead())
	{
		return;
	}

	TArray<ABaseStackableItem*> ItemsOfType;
	Backpack_GetStackableItemsOfType(StackableItemClass, ItemsOfType);

	for (ABaseStackableItem* ItemInBackpack : ItemsOfType)
	{
		RemoveAmount -= ItemInBackpack->RemoveFromStack(RemoveAmount);

		if (ItemInBackpack->IsStackEmpty())
		{
			Server_DestroyItem_Implementation(ItemInBackpack);
		}

		if (RemoveAmount <= 0)
		{
			return;
		}
	}
}

bool UInventoryComponent::Backpack_Server_RemoveFromExistingStacks_Validate(TSubclassOf<ABaseStackableItem> StackableItemClass, int RemoveAmount)
{
	return true;
}

int UInventoryComponent::Backpack_CountItemsOfType(TSubclassOf<ABaseItem> ItemType)
{
	int ItemsCount = 0;

	for (FBackpackItemWrapper ItemInBackpack : ItemsInBackpack)
	{
		if (IsValid(ItemInBackpack.Item) && ItemInBackpack.Item->GetClass() == ItemType.Get())
		{
			if (ABaseStackableItem* StackableItemInBackpack = Cast<ABaseStackableItem>(ItemInBackpack.Item))
			{
				ItemsCount += StackableItemInBackpack->GetStackSize();
			}
			else
			{
				ItemsCount++;
			}
		}
	}

	return ItemsCount;
}

int UInventoryComponent::Backpack_CountStackableItemsOfType(TSubclassOf<ABaseStackableItem> ItemType)
{
	int ItemsCount = 0;

	for (FBackpackItemWrapper ItemInBackpack : ItemsInBackpack)
	{
		if (IsValid(ItemInBackpack.Item) && ItemInBackpack.Item->GetClass() == ItemType.Get())
		{
			ABaseStackableItem* StackableItemInBackpack = Cast<ABaseStackableItem>(ItemInBackpack.Item);
			ItemsCount += StackableItemInBackpack->GetStackSize();
		}
	}

	return ItemsCount;
}

void UInventoryComponent::Backpack_GetItemsOfType(TSubclassOf<ABaseItem> ItemType, TArray<ABaseItem*> &ReturnArray)
{
	ReturnArray.Reset();
	for (FBackpackItemWrapper ItemInBackpack : ItemsInBackpack)
	{
		if (IsValid(ItemInBackpack.Item) && ItemInBackpack.Item->GetClass() == ItemType.Get())
		{
			ReturnArray.Add(ItemInBackpack.Item);
		}
	}

	if (ReturnArray.Num() > 1 && Cast<ABaseStackableItem>(ReturnArray[0]))
	{
		ReturnArray.Sort([](ABaseItem& LHS, ABaseItem& RHS)
		{
			ABaseStackableItem* StackableLHS = Cast<ABaseStackableItem>(&LHS);
			ABaseStackableItem* StackableRHS = Cast<ABaseStackableItem>(&RHS);
			return StackableLHS->GetStackSize() < StackableRHS->GetStackSize();
		});
	}
}

void UInventoryComponent::Backpack_GetStackableItemsOfType(TSubclassOf<ABaseStackableItem> ItemType, TArray<ABaseStackableItem*> &ReturnArray)
{
	ReturnArray.Reset();
	for (FBackpackItemWrapper ItemInBackpack : ItemsInBackpack)
	{
		if (IsValid(ItemInBackpack.Item) && ItemInBackpack.Item->GetClass() == ItemType.Get())
		{
			ReturnArray.Add(Cast<ABaseStackableItem>(ItemInBackpack.Item));
		}
	}

	ReturnArray.Sort([](ABaseStackableItem& LHS, ABaseStackableItem& RHS)
	{
		return LHS.GetStackSize() < RHS.GetStackSize();
	});
}

void UInventoryComponent::Armor_Server_PutItem_Implementation(AArmorItem* TheArmorItem)
{
	if (!CanMoveItem(TheArmorItem))
	{
		return;
	}

	RemoveFromPreviousSlot(TheArmorItem, false);
	AddItemIfNeeded(TheArmorItem);

	if (ArmorItem)
	{
		FIntPoint PlaceToPutItemTo = Backpack_FindPlaceToPutItemTo(ArmorItem);
		if (PlaceToPutItemTo.X != -1 && PlaceToPutItemTo.Y != -1)
		{
			Backpack_Server_PutItemTo(ArmorItem, PlaceToPutItemTo.X, PlaceToPutItemTo.Y);
		} else {
			Server_DropItem(ArmorItem);
		}
	}

	ArmorItem = TheArmorItem;
	TheArmorItem->SetActorHiddenInGame(true);
	PlayerCharacter->Client_PlaySound(ItemMoveSound);

	PlayerCharacter->SetArmorItem(ArmorItem);
	if (GetOwner()->GetNetMode() != NM_DedicatedServer)
	{
		OnRep_ArmorItem();
	}
}

bool UInventoryComponent::Armor_Server_PutItem_Validate(AArmorItem* TheArmorItem)
{
	return true;
}

void UInventoryComponent::SetWeaponItem(ABaseWeaponItem* TheWeaponItem)
{
	if (WeaponItem && WeaponItem != TheWeaponItem)
	{
		if (AFirearmWeaponItem* FirearmWeaponItem = Cast<AFirearmWeaponItem>(WeaponItem)) {
			FirearmWeaponItem->CancelReload();
		}
		WeaponItem->SetAnimState(EWeaponAnimState::OnGround);
		WeaponItem->SetActorHiddenInGame(true);
	}

	if (TheWeaponItem)
	{
		TheWeaponItem->SetActorHiddenInGame(false);
	}

	WeaponItem = TheWeaponItem;
	PlayerCharacter->SetWeaponItem(WeaponItem);
}

void UInventoryComponent::Server_DropAllItems_Implementation()
{
	TArray<ABaseItem*> AllItems_Copy = TArray<ABaseItem*>();
	for (ABaseItem* Item : AllItems)
	{
		AllItems_Copy.Add(Item);
	}
	for (ABaseItem* Item : AllItems_Copy)
	{
		Server_DropItem(Item);
	}
}

bool UInventoryComponent::Server_DropAllItems_Validate()
{
	return true;
}

void UInventoryComponent::Server_RemoveFromInventory_Implementation(ABaseItem* Item)
{
	if (!OwnsItem(Item))
	{
		return;
	}

	RemoveFromPreviousSlot(Item, false);
	AllItems.Remove(Item);
	Client_OnItemDropped(Item);
	Item->SetPlayerCharacter(nullptr);
	Item->SetInventoryComponent(nullptr);
	Item->SetOwner(nullptr);
}

bool UInventoryComponent::Server_RemoveFromInventory_Validate(ABaseItem* Item)
{
	return true;
}

void UInventoryComponent::Server_DestroyItem_Implementation(ABaseItem* Item)
{
	if (!CanMoveItem(Item))
	{
		return;
	}

	RemoveFromPreviousSlot(Item, false);
	AllItems.Remove(Item);
	Client_OnItemDropped(Item);
	Item->Destroy();
}

bool UInventoryComponent::Server_DestroyItem_Validate(ABaseItem* Item)
{
	return false;
}

void UInventoryComponent::Server_OnItemUsed_Implementation(ABaseItem* Item)
{
	if (!OwnsItem(Item) || !IsValid(PlayerCharacter) || PlayerCharacter->GetIsDead())
	{
		return;
	}

	if (AArmorItem* TheArmorItem = Cast<AArmorItem>(Item))
	{
		if (TheArmorItem == ArmorItem)
		{
			FIntPoint PlaceToPutItemTo = Backpack_FindPlaceToPutItemTo(TheArmorItem);
			Backpack_Server_PutItemTo(TheArmorItem, PlaceToPutItemTo.X, PlaceToPutItemTo.Y);
		}
		else
		{
			Armor_Server_PutItem(TheArmorItem);
		}

		return;
	}
	else if (ABaseWeaponItem* TheWeaponItem = Cast<ABaseWeaponItem>(Item))
	{
		if (TheWeaponItem == WeaponSlot1Item || TheWeaponItem == WeaponSlot2Item)
		{
			FIntPoint PlaceToPutItemTo = Backpack_FindPlaceToPutItemTo(TheWeaponItem);
			Backpack_Server_PutItemTo(TheWeaponItem, PlaceToPutItemTo.X, PlaceToPutItemTo.Y);
		}
		else
		{
			if (WeaponSlot1Item)
			{
				if (WeaponSlot2Item)
				{
					Weapon1_Server_PutItem(TheWeaponItem);
				}
				else
				{
					Weapon2_Server_PutItem(TheWeaponItem);
				}
			}
			else
			{
				Weapon1_Server_PutItem(TheWeaponItem);
			}
		}

		return;
	}
	else if (ABaseStackableItem* TheStackableItem = Cast<ABaseStackableItem>(Item))
	{
		TheStackableItem->RemoveFromStack(1);
		if (TheStackableItem->IsStackEmpty())
		{
			Server_DestroyItem_Implementation(TheStackableItem);
		}
	}
	else
	{
		Server_DestroyItem_Implementation(Item);
	}
}

bool UInventoryComponent::Server_OnItemUsed_Validate(ABaseItem* Item)
{
	return false;
}

void UInventoryComponent::Server_UseWeapon_Implementation(ABaseWeaponItem* TheWeaponItem)
{
	// A null weapon is intentional while performing a long action.
	if (IsValid(PlayerCharacter) && !PlayerCharacter->GetIsDead() && WeaponItem != TheWeaponItem)
	{
		if (!TheWeaponItem)
		{
			SetWeaponItem(TheWeaponItem);
		}
		else
		{
			if (TheWeaponItem == WeaponSlot1Item || TheWeaponItem == WeaponSlot2Item || TheWeaponItem == WeaponSlot3Item)
			{
				SetWeaponItem(TheWeaponItem);
			}
			else
			{
				if (WeaponSlot1Item)
				{
					SetWeaponItem(WeaponSlot1Item);
				}
				else if (WeaponSlot2Item)
				{
					SetWeaponItem(WeaponSlot2Item);
				}
				else if (WeaponSlot3Item)
				{
					SetWeaponItem(WeaponSlot3Item);
				}
			}
		}
	}
}

bool UInventoryComponent::Server_UseWeapon_Validate(ABaseWeaponItem* TheWeaponItem)
{
	return true;
}

ABaseWeaponItem* UInventoryComponent::GetWeapon1()
{
	return WeaponSlot1Item;
}

ABaseWeaponItem* UInventoryComponent::GetWeapon2()
{
	return WeaponSlot2Item;
}

ABaseWeaponItem* UInventoryComponent::GetWeapon3()
{
	return WeaponSlot3Item;
}

void UInventoryComponent::Weapon1_Server_PutItem_Implementation(ABaseWeaponItem* TheWeaponItem)
{
	ABaseWeaponItem* OldWeaponItem = WeaponItem;

	if (CanMoveItem(TheWeaponItem))
	{
		RemoveFromPreviousSlot(TheWeaponItem, true);
		AddItemIfNeeded(TheWeaponItem);

		if (WeaponSlot1Item)
		{
			if (!WeaponSlot2Item)
			{
				Weapon2_Server_PutItem(WeaponSlot1Item);
			}
			else
			{
				FIntPoint PlaceToPutItemTo = Backpack_FindPlaceToPutItemTo(WeaponSlot1Item);
				if (PlaceToPutItemTo.X != -1 && PlaceToPutItemTo.Y != -1)
				{
					Backpack_Server_PutItemTo(WeaponSlot1Item, PlaceToPutItemTo.X, PlaceToPutItemTo.Y);
				}
				else
				{
					Server_DropItem(WeaponSlot1Item);
				}
			}
		}

		WeaponSlot1Item = TheWeaponItem;
		if (GetOwner()->GetNetMode() != NM_DedicatedServer)
		{
			OnRep_WeaponSlot1Item();
		}
		TheWeaponItem->SetActorHiddenInGame(true);
		PlayerCharacter->Client_PlaySound(ItemMoveSound);

		if (OldWeaponItem == TheWeaponItem)
		{
			SetWeaponItem(OldWeaponItem);
		}
		else if (!WeaponItem)
		{
			SetWeaponItem(WeaponSlot1Item);
		}
	}
}

bool UInventoryComponent::Weapon1_Server_PutItem_Validate(ABaseWeaponItem* TheWeaponItem)
{
	return true;
}

void UInventoryComponent::Weapon2_Server_PutItem_Implementation(ABaseWeaponItem* TheWeaponItem)
{
	ABaseWeaponItem* OldWeaponItem = WeaponItem;

	if (CanMoveItem(TheWeaponItem))
	{
		RemoveFromPreviousSlot(TheWeaponItem, true);
		AddItemIfNeeded(TheWeaponItem);

		if (WeaponSlot2Item)
		{
			if (!WeaponSlot1Item)
			{
				Weapon1_Server_PutItem(WeaponSlot2Item);
			}
			else
			{
				FIntPoint PlaceToPutItemTo = Backpack_FindPlaceToPutItemTo(WeaponSlot2Item);
				if (PlaceToPutItemTo.X != -1 && PlaceToPutItemTo.Y != -1)
				{
					Backpack_Server_PutItemTo(WeaponSlot2Item, PlaceToPutItemTo.X, PlaceToPutItemTo.Y);
				}
				else
				{
					Server_DropItem(WeaponSlot2Item);
				}
			}
		}

		WeaponSlot2Item = TheWeaponItem;
		if (GetOwner()->GetNetMode() != NM_DedicatedServer)
		{
			OnRep_WeaponSlot2Item();
		}
		TheWeaponItem->SetActorHiddenInGame(true);
		PlayerCharacter->Client_PlaySound(ItemMoveSound);

		if (OldWeaponItem == TheWeaponItem)
		{
			SetWeaponItem(OldWeaponItem);
		}
		else if (!WeaponItem)
		{
			SetWeaponItem(WeaponSlot2Item);
		}
	}
}

bool UInventoryComponent::Weapon2_Server_PutItem_Validate(ABaseWeaponItem* TheWeaponItem)
{
	return true;
}




// ------------------------------------------------------------------------- Etc --------------------------------------------------------------------------

void UInventoryComponent::Client_OnItemPickedUp_Implementation(ABaseItem* Item)
{
	if (InventoryUI && IsValid(Item))
	{
		Item->CreateItemWidget(InventoryUI);
		// A drop and pickup in one frame can leave the replicated slot unchanged.
		OnItemUpdate(Item);
	}
}

void UInventoryComponent::Client_OnItemDropped_Implementation(ABaseItem* Item)
{
	if (IsValid(Item) && Item->HasWidgetFor(InventoryUI))
	{
		Item->RemoveItemWidget();
		if (ItemsAvailableForPickup.Contains(Item))
		{
			ShowPickupItem(Item);
		}
	}
}

void UInventoryComponent::OnRep_ItemsInBackpack()
{
	if (InventoryUI)
	{
		for (FBackpackItemWrapper ItemInBackpack : ItemsInBackpack)
		{
			Client_OnItemPickedUp_Implementation(ItemInBackpack.Item);
		}
	}
}

void UInventoryComponent::OnRep_ArmorItem()
{
	if (InventoryUI && ArmorItem)
	{
		Client_OnItemPickedUp_Implementation(ArmorItem);
	}
}

void UInventoryComponent::OnRep_WeaponSlot1Item()
{
	if (InventoryUI && WeaponSlot1Item)
	{
		Client_OnItemPickedUp_Implementation(WeaponSlot1Item);
	}
}

void UInventoryComponent::OnRep_WeaponSlot2Item()
{
	if (InventoryUI && WeaponSlot2Item)
	{
		Client_OnItemPickedUp_Implementation(WeaponSlot2Item);
	}
}

void UInventoryComponent::SetPickupSphere(USphereComponent* ThePickupSphere)
{
	if (IsValid(PickupSphere))
	{
		PickupSphere->OnComponentBeginOverlap.RemoveDynamic(this, &UInventoryComponent::OnItemBeginOverlap);
		PickupSphere->OnComponentEndOverlap.RemoveDynamic(this, &UInventoryComponent::OnItemEndOverlap);
	}
	for (ABaseItem* Item : ItemsAvailableForPickup)
	{
		if (IsValid(Item) && Item->HasWidgetFor(InventoryUI) && Item->GetOwner() != GetOwner())
		{
			Item->RemoveItemWidget();
		}
	}
	ItemsAvailableForPickup.Reset();
	PickupSphere = ThePickupSphere;
	if (!IsValid(PickupSphere))
	{
		return;
	}
	PickupSphere->OnComponentBeginOverlap.AddDynamic(this, &UInventoryComponent::OnItemBeginOverlap);
	PickupSphere->OnComponentEndOverlap.AddDynamic(this, &UInventoryComponent::OnItemEndOverlap);

	TArray<AActor*> Overlapping;
	PickupSphere->GetOverlappingActors(Overlapping, ABaseItem::StaticClass());
	for (AActor* Actor : Overlapping)
	{
		if (ABaseItem* Item = Cast<ABaseItem>(Actor); IsWorldPickup(Item))
		{
			ItemsAvailableForPickup.AddUnique(Item);
			ShowPickupItem(Item);
		}
	}
}

void UInventoryComponent::OnPossess()
{
	for (ABaseItem* Item : AllItems)
	{
		if (IsValid(Item))
		{
			Item->SetOwner(GetOwner());
			Item->SetInventoryComponent(this);
			Item->SetPlayerCharacter(PlayerCharacter);
			Item->SetPickable(false);
		}
	}
}

void UInventoryComponent::SetInventoryUI(UInventoryUI* TheInventoryUI)
{
	if (InventoryUI == TheInventoryUI)
	{
		return;
	}
	if (InventoryUI)
	{
		InventoryUI->OnDetached.Broadcast();
		InventoryUI->SetInventoryComponent(nullptr);
	}
	InventoryUI = TheInventoryUI;
	if (!InventoryUI)
	{
		return;
	}

	OnRep_ItemsInBackpack();
	OnRep_ArmorItem();
	OnRep_WeaponSlot1Item();
	OnRep_WeaponSlot2Item();
	for (ABaseItem* Item : ItemsAvailableForPickup)
	{
		if (!AllItems.Contains(Item))
		{
			ShowPickupItem(Item);
		}
	}
}

void UInventoryComponent::OnItemUpdate(ABaseItem* Item)
{
	if (IsValid(Item) && Item->HasWidgetFor(InventoryUI))
	{
		FBackpackItemWrapper BackpackItemWrapper = Backpack_GetItemWrapper(Item);
		if (BackpackItemWrapper != EMPTY_BACKPACK_ITEM_WRAPPER)
		{
			InventoryUI->PutItemToBackpack(Item->GetItemWidget(), BackpackItemWrapper.InventoryPosition);

			return;
		}

		if (Item == ArmorItem)
		{
			InventoryUI->PutItemToArmorSlot(Item->GetItemWidget());

			return;
		}

		if (Item == WeaponSlot1Item)
		{
			InventoryUI->PutItemToWeapon1Slot(Item->GetItemWidget());

			return;
		}

		if (Item == WeaponSlot2Item)
		{
			InventoryUI->PutItemToWeapon2Slot(Item->GetItemWidget());

			return;
		}
	}
}

void UInventoryComponent::DestroyAllItems()
{
	for (ABaseItem* Item : AllItems)
	{
		if (IsValid(Item))
		{
			Item->Destroy();
		}
	}
}
