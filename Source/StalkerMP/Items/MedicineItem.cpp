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
	Args.Add("RadiationRemoval", RadiationRemoval);
}

void AMedicineItem::Server_Use_Implementation()
{
	if (!HasAuthority() || bCompletingUse || !IsValid(PlayerCharacter) || PlayerCharacter->GetHealth() <= 0.f || IsStackEmpty())
	{
		return;
	}

	const bool bCanHeal = FMath::IsFinite(HealAmount) && HealAmount > 0.f
		&& PlayerCharacter->GetHealth() < PlayerCharacter->GetMaxHealth();
	const bool bCanRemoveRadiation = FMath::IsFinite(RadiationRemoval) && RadiationRemoval > 0.f
		&& PlayerCharacter->GetRadiation() > 0.f;
	if (bCanHeal || bCanRemoveRadiation)
	{
		Super::Server_Use_Implementation();
	}
}

void AMedicineItem::AfterUse()
{
	if (!HasAuthority() || bCompletingUse || !IsValid(PlayerCharacter) || PlayerCharacter->GetIsDead()
		|| GetOwner() != PlayerCharacter || !IsValid(InventoryComponent) || InventoryComponent->GetOwner() != PlayerCharacter
		|| IsStackEmpty() || PlayerCharacter->GetHealth() <= 0.f)
	{
		return;
	}

	const bool bHasHeal = FMath::IsFinite(HealAmount) && HealAmount > 0.f;
	const bool bHasRadiationRemoval = FMath::IsFinite(RadiationRemoval) && RadiationRemoval > 0.f;
	if (!bHasHeal && !bHasRadiationRemoval)
	{
		return;
	}

	TGuardValue<bool> CompletingUse(bCompletingUse, true);
	// Preserve the existing cost if another source finished restoring us during the timer.
	bool bApplied = false;
	if (bHasHeal)
	{
		const bool bAlreadyFull = PlayerCharacter->GetHealth() >= PlayerCharacter->GetMaxHealth();
		bApplied |= bAlreadyFull || PlayerCharacter->GetHealthComponent()->TryHeal(HealAmount, this) > 0.f;
	}
	if (bHasRadiationRemoval)
	{
		const bool bAlreadyClean = PlayerCharacter->GetRadiation() <= 0.f;
		bApplied |= bAlreadyClean || PlayerCharacter->GetHealthComponent()->TryRemoveRadiation(RadiationRemoval, this) > 0.f;
	}

	if (bApplied)
	{
		Super::AfterUse();
	}
}
