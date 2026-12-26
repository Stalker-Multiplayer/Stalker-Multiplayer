#include "ZoneGameplayAbility_UseConsumable.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Items/BaseItem.h"
#include "StalkerMP/Items/InventoryComponent.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"

UZoneGameplayAbility_UseConsumable::UZoneGameplayAbility_UseConsumable()
{
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	SetAssetTags(FGameplayTagContainer(ZoneGameplayTags::Ability_UseConsumable));
	ActivationOwnedTags.AddTag(ZoneGameplayTags::State_UsingItem);
	ActivationBlockedTags.AddTag(ZoneGameplayTags::State_Dead);
	ActivationBlockedTags.AddTag(ZoneGameplayTags::State_Sprinting);
	ActivationBlockedTags.AddTag(ZoneGameplayTags::State_UsingItem);

	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = ZoneGameplayTags::Ability_UseConsumable;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);
}

void UZoneGameplayAbility_UseConsumable::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	if (!HasAuthority(&ActivationInfo) || !TriggerEventData)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	APlayerCharacter* Character = Cast<APlayerCharacter>(ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr);
	ABaseItem* Item = const_cast<ABaseItem*>(Cast<ABaseItem>(TriggerEventData->OptionalObject.Get()));
	UInventoryComponent* Inventory = Character ? Character->GetInventory() : nullptr;

	const float Duration = TriggerEventData->EventMagnitude > 0.f
		? TriggerEventData->EventMagnitude
		: (Item ? Item->GetLongUseTime() : 0.f);

	if (!IsValid(Character) || Character->GetIsDead() || !IsValid(Item) || !IsValid(Inventory)
		|| !Inventory->OwnsItem(Item) || !FMath::IsFinite(Duration) || Duration <= 0.f
		|| Character->GetWeaponHoldState() == EWeaponHoldState::Hiding)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	TargetItem = Item;
	ObservedInventory = Inventory;
	StartInventoryRevision = Item->GetInventoryRevision();
	UseDuration = Duration;
	PendingUseSound = Item->GetUseSound();
	PendingAfterUseSound = Item->GetAfterUseSound();
	bCompletingUse = false;

	InventoryChangedHandle = Inventory->OnContentsChanged.AddUObject(
		this, &UZoneGameplayAbility_UseConsumable::OnInventoryContentsChanged);

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
	{
		SprintTagHandle = ASC->RegisterGameplayTagEvent(
			ZoneGameplayTags::State_Sprinting, EGameplayTagEventType::NewOrRemoved)
			.AddUObject(this, &UZoneGameplayAbility_UseConsumable::OnBlockingTagChanged);
		DeadTagHandle = ASC->RegisterGameplayTagEvent(
			ZoneGameplayTags::State_Dead, EGameplayTagEventType::NewOrRemoved)
			.AddUObject(this, &UZoneGameplayAbility_UseConsumable::OnBlockingTagChanged);
	}

	const float HolsterDuration = Character->PrepareConsumableHolster(Item);
	if (FMath::IsFinite(HolsterDuration) && HolsterDuration > 0.f)
	{
		UAbilityTask_WaitDelay* HolsterTask = UAbilityTask_WaitDelay::WaitDelay(this, HolsterDuration);
		if (!HolsterTask)
		{
			EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
			return;
		}
		HolsterTask->OnFinish.AddDynamic(this, &UZoneGameplayAbility_UseConsumable::OnHolsterFinished);
		HolsterTask->ReadyForActivation();
	}
	else
	{
		StartUsePhase();
	}
}

void UZoneGameplayAbility_UseConsumable::OnHolsterFinished()
{
	if (!IsConsumableStillValid())
	{
		CancelAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
		return;
	}

	StartUsePhase();
}

void UZoneGameplayAbility_UseConsumable::StartUsePhase()
{
	APlayerCharacter* Character = Cast<APlayerCharacter>(GetAvatarActorFromActorInfo());
	if (!IsValid(Character) || !IsConsumableStillValid())
	{
		CancelAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
		return;
	}

	Character->BeginConsumableAction(TargetItem.Get(), UseDuration, PendingUseSound.Get());

	UAbilityTask_WaitDelay* UseTask = UAbilityTask_WaitDelay::WaitDelay(this, UseDuration);
	if (!UseTask)
	{
		CancelAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
		return;
	}
	UseTask->OnFinish.AddDynamic(this, &UZoneGameplayAbility_UseConsumable::OnUseDelayFinished);
	UseTask->ReadyForActivation();
}

void UZoneGameplayAbility_UseConsumable::OnUseDelayFinished()
{
	APlayerCharacter* Character = Cast<APlayerCharacter>(GetAvatarActorFromActorInfo());
	if (!IsValid(Character) || !IsConsumableStillValid())
	{
		CancelAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
		return;
	}

	bCompletingUse = true;
	UnbindListeners();

	ABaseItem* Item = TargetItem.Get();
	USoundBase* AfterUseSound = PendingAfterUseSound.Get();
	const uint32 Revision = StartInventoryRevision;

	Character->ClearActiveConsumableItem();
	if (IsValid(Item))
	{
		Item->FinishUse(Character, Revision);
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);

	if (AfterUseSound && IsValid(Character) && !Character->GetIsDead())
	{
		Character->Multicast_PlaySound(AfterUseSound);
	}
}

void UZoneGameplayAbility_UseConsumable::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	UnbindListeners();

	if (APlayerCharacter* Character = Cast<APlayerCharacter>(ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr))
	{
		Character->FinishConsumableAction();
	}

	TargetItem.Reset();
	ObservedInventory.Reset();
	PendingUseSound.Reset();
	PendingAfterUseSound.Reset();
	StartInventoryRevision = 0;
	UseDuration = 0.f;
	bCompletingUse = false;

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UZoneGameplayAbility_UseConsumable::OnInventoryContentsChanged()
{
	if (!bCompletingUse && !IsConsumableStillValid())
	{
		CancelAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
	}
}

void UZoneGameplayAbility_UseConsumable::OnBlockingTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	if (!bCompletingUse && NewCount > 0)
	{
		CancelAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
	}
}

bool UZoneGameplayAbility_UseConsumable::IsConsumableStillValid() const
{
	const APlayerCharacter* Character = Cast<APlayerCharacter>(GetAvatarActorFromActorInfo());
	const UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	const ABaseItem* Item = TargetItem.Get();
	const UInventoryComponent* Inventory = ObservedInventory.Get();

	if (!IsValid(Character) || Character->GetIsDead() || !IsValid(ASC)
		|| !IsValid(Item) || !IsValid(Inventory))
	{
		return false;
	}

	if (ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Dead)
		|| ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Sprinting))
	{
		return false;
	}

	return Item->GetInventoryRevision() == StartInventoryRevision && Inventory->OwnsItem(Item);
}

void UZoneGameplayAbility_UseConsumable::UnbindListeners()
{
	if (UInventoryComponent* Inventory = ObservedInventory.Get(); IsValid(Inventory) && InventoryChangedHandle.IsValid())
	{
		Inventory->OnContentsChanged.Remove(InventoryChangedHandle);
	}
	InventoryChangedHandle.Reset();

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo(); IsValid(ASC))
	{
		if (SprintTagHandle.IsValid())
		{
			ASC->UnregisterGameplayTagEvent(SprintTagHandle, ZoneGameplayTags::State_Sprinting, EGameplayTagEventType::NewOrRemoved);
		}
		if (DeadTagHandle.IsValid())
		{
			ASC->UnregisterGameplayTagEvent(DeadTagHandle, ZoneGameplayTags::State_Dead, EGameplayTagEventType::NewOrRemoved);
		}
	}
	SprintTagHandle.Reset();
	DeadTagHandle.Reset();
}
