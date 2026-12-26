#include "InventoryComponent.h"

#include "ArmorItem.h"
#include "BaseStackableItem.h"
#include "BaseWeaponItem.h"
#include "DeadBodyBackpack.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

UInventoryComponent::UInventoryComponent()
{
	SetIsReplicatedByDefault(true);
}

void UInventoryComponent::PostInitProperties()
{
	Super::PostInitProperties();
	if (!HasAnyFlags(RF_ClassDefaultObject))
	{
		BackpackItems.OnChanged = [this]() { HandleBackpackFastArrayChanged(); };
	}
}

void UInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	Params.Condition = COND_OwnerOnly;

	DOREPLIFETIME_WITH_PARAMS_FAST(UInventoryComponent, BackpackItems, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UInventoryComponent, Armor, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UInventoryComponent, Weapon1, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UInventoryComponent, Weapon2, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UInventoryComponent, WeaponSlot3Item, Params);
}

void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	BackpackItems.OnChanged = [this]() { HandleBackpackFastArrayChanged(); };
	SyncCachedContents();
	if (GetOwner()->HasAuthority() && WeaponSlot3ItemClass)
	{
		FActorSpawnParameters SpawnInfo;
		SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		WeaponSlot3Item = GetWorld()->SpawnActor<ABaseWeaponItem>(WeaponSlot3ItemClass, GetComponentTransform(), SpawnInfo);
		MARK_PROPERTY_DIRTY_FROM_NAME(UInventoryComponent, WeaponSlot3Item, this);
		if (WeaponSlot3Item)
		{
			WeaponSlot3Item->OnDestroyed.AddUniqueDynamic(this, &UInventoryComponent::OnItemDestroyed);
			WeaponSlot3Item->SetHolder(GetOwner());
		}
	}
}

void UInventoryComponent::OnRep_Equipment()
{
	SyncCachedContents();
	OnContentsChanged.Broadcast();
}

void UInventoryComponent::HandleBackpackFastArrayChanged()
{
	SyncCachedContents();
	OnContentsChanged.Broadcast();
}

void UInventoryComponent::SyncCachedContents()
{
	CachedContents.Backpack = BackpackItems.Items;
	CachedContents.Armor = Armor;
	CachedContents.Weapon1 = Weapon1;
	CachedContents.Weapon2 = Weapon2;
}

void UInventoryComponent::ApplyContents(const FInventoryContents& Next)
{
	if (BackpackItems.SyncFrom(Next.Backpack))
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(UInventoryComponent, BackpackItems, this);
	}
	if (Armor != Next.Armor)
	{
		Armor = Next.Armor;
		MARK_PROPERTY_DIRTY_FROM_NAME(UInventoryComponent, Armor, this);
	}
	if (Weapon1 != Next.Weapon1)
	{
		Weapon1 = Next.Weapon1;
		MARK_PROPERTY_DIRTY_FROM_NAME(UInventoryComponent, Weapon1, this);
	}
	if (Weapon2 != Next.Weapon2)
	{
		Weapon2 = Next.Weapon2;
		MARK_PROPERTY_DIRTY_FROM_NAME(UInventoryComponent, Weapon2, this);
	}
	SyncCachedContents();
}

bool UInventoryComponent::RemoveFromContents(ABaseItem* Item)
{
	if (!Item)
	{
		return false;
	}

	bool bRemoved = false;
	if (Armor.Get() == Item)
	{
		Armor = nullptr;
		MARK_PROPERTY_DIRTY_FROM_NAME(UInventoryComponent, Armor, this);
		bRemoved = true;
	}
	else if (Weapon1.Get() == Item)
	{
		Weapon1 = nullptr;
		MARK_PROPERTY_DIRTY_FROM_NAME(UInventoryComponent, Weapon1, this);
		bRemoved = true;
	}
	else if (Weapon2.Get() == Item)
	{
		Weapon2 = nullptr;
		MARK_PROPERTY_DIRTY_FROM_NAME(UInventoryComponent, Weapon2, this);
		bRemoved = true;
	}
	else if (BackpackItems.RemoveItem(Item))
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(UInventoryComponent, BackpackItems, this);
		bRemoved = true;
	}

	if (bRemoved)
	{
		SyncCachedContents();
	}
	return bRemoved;
}

void UInventoryComponent::ClearContents()
{
	if (BackpackItems.Clear())
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(UInventoryComponent, BackpackItems, this);
	}
	if (Armor != nullptr)
	{
		Armor = nullptr;
		MARK_PROPERTY_DIRTY_FROM_NAME(UInventoryComponent, Armor, this);
	}
	if (Weapon1 != nullptr)
	{
		Weapon1 = nullptr;
		MARK_PROPERTY_DIRTY_FROM_NAME(UInventoryComponent, Weapon1, this);
	}
	if (Weapon2 != nullptr)
	{
		Weapon2 = nullptr;
		MARK_PROPERTY_DIRTY_FROM_NAME(UInventoryComponent, Weapon2, this);
	}
	SyncCachedContents();
}

void UInventoryComponent::OnItemDestroyed(AActor* Actor)
{
	if (!IsValid(GetOwner()) || GetOwner()->IsActorBeingDestroyed())
	{
		return;
	}
	if (WeaponSlot3Item.Get() == Actor)
	{
		WeaponSlot3Item = nullptr;
		MARK_PROPERTY_DIRTY_FROM_NAME(UInventoryComponent, WeaponSlot3Item, this);
	}
	else if (!RemoveFromContents(Cast<ABaseItem>(Actor)))
	{
		return;
	}
	RefreshEquipment();
	OnContentsChanged.Broadcast();
}

APlayerCharacter* UInventoryComponent::GetCharacter() const
{
	return Cast<APlayerCharacter>(GetOwner());
}

bool UInventoryComponent::OwnsItem(const ABaseItem* Item) const
{
	return IsValid(GetOwner()) && GetOwner()->HasAuthority() && IsValid(Item) && !Item->IsActorBeingDestroyed()
		&& Item->GetOwner() == GetOwner() && Item->GetInventoryComponent() == this
		&& (CachedContents.Contains(Item) || WeaponSlot3Item.Get() == Item);
}

bool UInventoryComponent::CanMoveItem(ABaseItem* Item) const
{
	const APlayerCharacter* Character = GetCharacter();
	if (!IsValid(Character) || !Character->HasAuthority() || Character->GetIsDead()
		|| !IsValid(Item) || Item->IsActorBeingDestroyed() || Item == WeaponSlot3Item.Get())
	{
		return false;
	}
	if (OwnsItem(Item))
	{
		return true;
	}
	if (Item->GetInventoryComponent())
	{
		return false;
	}

	// ActionSphere radius is 180 cm. Retain the existing capsule and network margin.
	constexpr float Reach = 260.f;
	const ADeadBodyBackpack* Container = Cast<ADeadBodyBackpack>(Item->GetOwner());
	if (Container)
	{
		return IsValid(Container) && !Container->IsActorBeingDestroyed() && Container->GetContents().Contains(Item)
			&& FVector::DistSquared(Character->GetActorLocation(), Container->GetActorLocation()) <= FMath::Square(Reach);
	}
	return !Item->GetOwner() && Item->GetCanBePickedUp()
		&& FVector::DistSquared(Character->GetActorLocation(), Item->GetActorLocation()) <= FMath::Square(Reach);
}

bool UInventoryComponent::CanPickupItem(ABaseItem* Item) const
{
	if (!IsValid(Item) || CachedContents.Contains(Item) || Item == WeaponSlot3Item.Get())
	{
		return false;
	}
	if ((!Armor && Item->IsA<AArmorItem>()) || ((!Weapon1 || !Weapon2) && Item->IsA<ABaseWeaponItem>()))
	{
		return true;
	}
	if (ABaseStackableItem* Stack = Cast<ABaseStackableItem>(Item))
	{
		if (Stack->IsStackEmpty())
		{
			return false;
		}
		for (const FBackpackEntry& Entry : BackpackItems.Items)
		{
			if (IsValid(Entry.Item) && Entry.Item->GetClass() == Stack->GetClass()
				&& CastChecked<ABaseStackableItem>(Entry.Item)->GetFreeStackSize() > 0)
			{
				return true;
			}
		}
	}
	return CachedContents.FindSpace(Item, BackpackSize).X != INDEX_NONE;
}

void UInventoryComponent::Server_PickupItem_Implementation(ABaseItem* Item)
{
	TryPickup(Item);
}

int32 UInventoryComponent::TryPickup(ABaseItem* Item)
{
	if (!CanMoveItem(Item) || OwnsItem(Item))
	{
		return 0;
	}

	if (Item->IsA<AArmorItem>() && !Armor)
	{
		return MoveItem(Item, ESlotType::ST_Armor, FIntPoint::ZeroValue) ? 1 : 0;
	}
	if (Item->IsA<ABaseWeaponItem>() && (!Weapon1 || !Weapon2))
	{
		return MoveItem(Item, Weapon1 ? ESlotType::ST_Weapon2 : ESlotType::ST_Weapon1, FIntPoint::ZeroValue) ? 1 : 0;
	}

	int32 Moved = 0;
	int32 Remaining = 1;
	if (ABaseStackableItem* Source = Cast<ABaseStackableItem>(Item))
	{
		if (Source->IsStackEmpty())
		{
			return 0;
		}
		TArray<ABaseStackableItem*> Targets;
		Backpack_GetStackableItemsOfType(Source->GetClass(), Targets);
		for (int32 Index = Targets.Num() - 1; Index >= 0; --Index)
		{
			Moved += MergeStack(Source, Targets[Index]);
			if (!IsValid(Source) || Source->IsStackEmpty())
			{
				return Moved;
			}
		}
		Remaining = Source->GetStackSize();
	}

	const FIntPoint Position = CachedContents.FindSpace(Item, BackpackSize);
	if (Position.X != INDEX_NONE && MoveItem(Item, ESlotType::ST_None, Position))
	{
		Moved += Remaining;
	}
	return Moved;
}

void UInventoryComponent::Server_MoveItem_Implementation(ABaseItem* Item, ESlotType Slot, FIntPoint Position)
{
	if (!CanMoveItem(Item))
	{
		return;
	}
	if (Slot == ESlotType::ST_None)
	{
		ABaseStackableItem* Source = Cast<ABaseStackableItem>(Item);
		ABaseStackableItem* Target = Cast<ABaseStackableItem>(CachedContents.At(Position));
		if (Source && Target && Source != Target)
		{
			MergeStack(Source, Target);
			return;
		}
	}
	MoveItem(Item, Slot, Position);
}

bool UInventoryComponent::MoveItem(ABaseItem* Item, ESlotType Slot, FIntPoint Position)
{
	if (!CanMoveItem(Item))
	{
		return false;
	}

	FInventoryContents Next = CachedContents;
	ABaseItem* Drop = nullptr;
	if (!Next.TryPlace(Item, Slot, Position, BackpackSize, Drop) || (Drop && !OwnsItem(Drop)))
	{
		return false;
	}

	const bool bPickup = !OwnsItem(Item);
	ADeadBodyBackpack* Container = Cast<ADeadBodyBackpack>(Item->GetOwner());
	if (Container)
	{
		if (!Container->RemoveItem(Item))
		{
			return false;
		}
		Item->OnDestroyed.RemoveDynamic(Container, &ADeadBodyBackpack::OnItemDestroyed);
	}
	ApplyContents(Next);
	if (bPickup)
	{
		Item->OnDestroyed.AddUniqueDynamic(this, &UInventoryComponent::OnItemDestroyed);
		Item->SetHolder(GetOwner());
	}
	RefreshEquipment(Slot == ESlotType::ST_None ? nullptr : Cast<ABaseWeaponItem>(Item));
	if (Drop)
	{
		DropAtFeet(Drop);
	}

	if (Container)
	{
		Container->NotifyChanged();
	}
	OnContentsChanged.Broadcast();
	APlayerCharacter* Character = GetCharacter();
	if (bPickup && PickupSound && Character->GetController())
	{
		Character->Multicast_PlaySound(PickupSound);
	}
	if (ItemMoveSound && Character->GetController())
	{
		Character->Client_PlaySound(ItemMoveSound);
	}
	return true;
}

void UInventoryComponent::Server_DropItem_Implementation(ABaseItem* Item)
{
	if (!OwnsItem(Item) || !CanMoveItem(Item) || !RemoveFromContents(Item))
	{
		return;
	}
	RefreshEquipment();
	DropAtFeet(Item);
	OnContentsChanged.Broadcast();
}

void UInventoryComponent::DropAtFeet(ABaseItem* Item)
{
	Item->OnDestroyed.RemoveDynamic(this, &UInventoryComponent::OnItemDestroyed);
	APlayerCharacter* Character = GetCharacter();
	const FTransform Offset = Item->GetSpawnTransformOffset();
	FVector Location = Character->GetActorLocation() + Offset.GetLocation();
	Location.Z -= Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	FRotator Rotation = Character->GetActorRotation() + Offset.Rotator();
	Rotation.Yaw += 90;
	Item->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Item->SetActorLocationAndRotation(Location, Rotation, false, nullptr, ETeleportType::ResetPhysics);
	Item->SetHolder(nullptr);
	if (DropSound)
	{
		Character->Multicast_PlaySound(DropSound);
	}
}

int32 UInventoryComponent::MergeStack(ABaseStackableItem* Source, ABaseStackableItem* Target)
{
	if (!CanMoveItem(Source) || !OwnsItem(Target) || Source == Target || Target->GetClass() != Source->GetClass())
	{
		return 0;
	}
	const int32 Added = Target->AddToStack(Source->GetStackSize());
	if (Added > 0)
	{
		Source->RemoveFromStack(Added);
		if (Source->IsStackEmpty())
		{
			if (PickupSound && !OwnsItem(Source))
			{
				GetCharacter()->Multicast_PlaySound(PickupSound);
			}
			DestroyConsumedItem(Source);
		}
		if (ItemMoveSound && GetCharacter()->GetController())
		{
			GetCharacter()->Client_PlaySound(ItemMoveSound);
		}
	}
	return Added;
}

void UInventoryComponent::DestroyConsumedItem(ABaseItem* Item)
{
	if (!CanMoveItem(Item))
	{
		return;
	}
	// OnDestroyed removes the item from the current holder, including external destruction.
	Item->Destroy();
}

void UInventoryComponent::RemoveFromStacks(TSubclassOf<ABaseStackableItem> ItemClass, int32 Amount)
{
	if (!GetOwner()->HasAuthority() || !ItemClass || Amount <= 0 || !GetCharacter() || GetCharacter()->GetIsDead())
	{
		return;
	}
	TArray<ABaseStackableItem*> Items;
	Backpack_GetStackableItemsOfType(ItemClass, Items);
	for (ABaseStackableItem* Stack : Items)
	{
		if (!OwnsItem(Stack))
		{
			continue;
		}
		Amount -= Stack->RemoveFromStack(Amount);
		if (Stack->IsStackEmpty())
		{
			DestroyConsumedItem(Stack);
		}
		if (Amount == 0)
		{
			break;
		}
	}
}

int32 UInventoryComponent::Backpack_CountStackableItemsOfType(TSubclassOf<ABaseStackableItem> ItemType) const
{
	int32 Count = 0;
	for (const FBackpackEntry& Entry : BackpackItems.Items)
	{
		if (IsValid(Entry.Item) && Entry.Item->GetClass() == ItemType.Get())
		{
			Count += CastChecked<ABaseStackableItem>(Entry.Item)->GetStackSize();
		}
	}
	return Count;
}

void UInventoryComponent::Backpack_GetStackableItemsOfType(TSubclassOf<ABaseStackableItem> ItemType,
	TArray<ABaseStackableItem*>& Result) const
{
	Result.Reset();
	for (const FBackpackEntry& Entry : BackpackItems.Items)
	{
		if (IsValid(Entry.Item) && Entry.Item->GetClass() == ItemType.Get())
		{
			Result.Add(CastChecked<ABaseStackableItem>(Entry.Item));
		}
	}
	Result.Sort([](ABaseStackableItem& Left, ABaseStackableItem& Right)
	{
		return Left.GetStackSize() < Right.GetStackSize();
	});
}

void UInventoryComponent::OnItemUsed(ABaseItem* Item)
{
	if (!OwnsItem(Item) || !CanMoveItem(Item))
	{
		return;
	}

	if (Armor.Get() == Item || Weapon1.Get() == Item || Weapon2.Get() == Item)
	{
		MoveItem(Item, ESlotType::ST_None, CachedContents.FindSpace(Item, BackpackSize));
	}
	else if (Item->IsA<AArmorItem>())
	{
		MoveItem(Item, ESlotType::ST_Armor, FIntPoint::ZeroValue);
	}
	else if (Item->IsA<ABaseWeaponItem>())
	{
		const ESlotType Slot = Weapon1 && !Weapon2 ? ESlotType::ST_Weapon2 : ESlotType::ST_Weapon1;
		MoveItem(Item, Slot, FIntPoint::ZeroValue);
	}
	else
	{
		if (ABaseStackableItem* Stack = Cast<ABaseStackableItem>(Item))
		{
			Stack->RemoveFromStack(1);
			if (!Stack->IsStackEmpty())
			{
				return;
			}
		}
		DestroyConsumedItem(Item);
	}
}

ABaseWeaponItem* UInventoryComponent::GetWeapon1() const { return Weapon1.Get(); }
ABaseWeaponItem* UInventoryComponent::GetWeapon2() const { return Weapon2.Get(); }
ABaseWeaponItem* UInventoryComponent::GetWeapon3() const { return WeaponSlot3Item.Get(); }

bool UInventoryComponent::CanSelectWeapon(const ABaseWeaponItem* Item) const
{
	const APlayerCharacter* Character = GetCharacter();
	return IsValid(Character) && !Character->GetIsDead() && OwnsItem(Item)
		&& (Item == GetWeapon1() || Item == GetWeapon2() || Item == GetWeapon3());
}

void UInventoryComponent::SelectWeapon(ABaseWeaponItem* Item)
{
	APlayerCharacter* Character = GetCharacter();
	if (!IsValid(Character) || !Character->HasAuthority() || Character->GetWeaponItem() == Item
		|| (Item && !CanSelectWeapon(Item)))
	{
		return;
	}

	Character->SetWeaponItem(Item);
}

void UInventoryComponent::RefreshEquipment(ABaseWeaponItem* Preferred)
{
	APlayerCharacter* Character = GetCharacter();
	Character->SetArmorItem(Armor.Get());
	ABaseWeaponItem* Active = Character->GetWeaponItem();
	if (Active && Active != GetWeapon1() && Active != GetWeapon2() && Active != GetWeapon3())
	{
		SelectWeapon(GetWeapon1() ? GetWeapon1() : (GetWeapon2() ? GetWeapon2() : GetWeapon3()));
	}
	else if (!Active && Preferred && !Character->IsDoingLongAction())
	{
		SelectWeapon(Preferred);
	}
}

void UInventoryComponent::OnPossess()
{
	if (GetOwner()->HasAuthority())
	{
		for (ABaseItem* Item : CachedContents.GetItems())
		{
			Item->OnPossess();
		}
		if (IsValid(WeaponSlot3Item))
		{
			WeaponSlot3Item->OnPossess();
		}
	}
}

void UInventoryComponent::FillDeadBodyBackpack(ADeadBodyBackpack* Container)
{
	APlayerCharacter* Character = GetCharacter();
	if (!IsValid(Character) || !Character->HasAuthority() || !Character->GetIsDead()
		|| !IsValid(Container) || Container->GetWorld() != GetWorld() || Container->BackpackSize != FIntPoint::ZeroValue)
	{
		return;
	}

	SelectWeapon(nullptr);
	Character->SetArmorItem(nullptr);
	Container->SetBackpackSize(BackpackSize);
	Container->ApplyContents(CachedContents);
	ClearContents();
	for (ABaseItem* Item : Container->GetContents().GetItems())
	{
		Item->OnDestroyed.RemoveDynamic(this, &UInventoryComponent::OnItemDestroyed);
		Item->OnDestroyed.AddUniqueDynamic(Container, &ADeadBodyBackpack::OnItemDestroyed);
		Item->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		Item->SetHolder(Container);
	}
	Container->NotifyChanged();
	OnContentsChanged.Broadcast();
}

void UInventoryComponent::DestroyAllItems()
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	TArray<ABaseItem*> Remaining = CachedContents.GetItems();
	if (IsValid(WeaponSlot3Item))
	{
		Remaining.Add(WeaponSlot3Item.Get());
	}
	ClearContents();
	if (WeaponSlot3Item != nullptr)
	{
		WeaponSlot3Item = nullptr;
		MARK_PROPERTY_DIRTY_FROM_NAME(UInventoryComponent, WeaponSlot3Item, this);
	}
	for (ABaseItem* Item : Remaining)
	{
		if (Item->GetOwner() == GetOwner())
		{
			Item->Destroy();
		}
	}
}
