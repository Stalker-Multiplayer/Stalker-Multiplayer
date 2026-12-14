// Fill out your copyright notice in the Description page of Project Settings.

#include "MedicineItem.h"

#include "StalkerMP/Health/HealthComponent.h"
#include "StalkerMP/Items/InventoryComponent.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"


AMedicineItem::AMedicineItem()
{
	CanBeUsed = true;
}

void AMedicineItem::AddItemDetailArguments(FFormatNamedArguments& Args) const
{
	Super::AddItemDetailArguments(Args);

	Args.Add("HealAmount", HealAmount);
}

void AMedicineItem::Server_Use_Implementation()
{
	if (HasAuthority() && !bCompletingUse && IsValid(PlayerCharacter) && PlayerCharacter->GetHealth() > 0.f
		&& PlayerCharacter->GetHealth() < PlayerCharacter->GetMaxHealth() && !IsStackEmpty()
		&& FMath::IsFinite(HealAmount) && HealAmount > 0.f)
	{
		Super::Server_Use_Implementation();
	}
}

void AMedicineItem::AfterUse()
{
	if (!HasAuthority() || bCompletingUse || !IsValid(PlayerCharacter) || PlayerCharacter->GetIsDead()
		|| GetOwner() != PlayerCharacter || !IsValid(InventoryComponent) || InventoryComponent->GetOwner() != PlayerCharacter
		|| IsStackEmpty() || !FMath::IsFinite(HealAmount) || HealAmount <= 0.f || PlayerCharacter->GetHealth() <= 0.f)
	{
		return;
	}

	TGuardValue<bool> CompletingUse(bCompletingUse, true);
	// Preserve the existing cost if another source finished healing us during the timer.
	const bool bAlreadyFull = PlayerCharacter->GetHealth() >= PlayerCharacter->GetMaxHealth();
	if (bAlreadyFull || PlayerCharacter->GetHealthComponent()->TryHeal(HealAmount, this) > 0.f)
	{
		Super::AfterUse();
	}
}
