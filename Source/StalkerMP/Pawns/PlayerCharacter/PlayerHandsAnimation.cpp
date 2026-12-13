// Fill out your copyright notice in the Description page of Project Settings.

#include "PlayerHandsAnimation.h"

#include "StalkerMP/DataClasses/GlobalEnums.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/Items/BaseWeaponItem.h"
#include "StalkerMP/Items/FirearmWeaponItem.h"


void UPlayerHandsAnimation::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	PlayerCharacter = Cast<APlayerCharacter>(TryGetPawnOwner());
	ABaseWeaponItem* Weapon = PlayerCharacter ? PlayerCharacter->GetWeaponItem() : nullptr;
	if (!Weapon)
	{
		return;
	}

	const float DrawTime = Weapon->GetDrawTime();
	const float HolsterTime = Weapon->GetHolsterTime();
	DrawAnimationRate = DrawTime > KINDA_SMALL_NUMBER ? DrawAnimationLength / DrawTime : 1.0f;
	HolsterAnimationRate = HolsterTime > KINDA_SMALL_NUMBER ? HolsterAnimationLength / HolsterTime : 1.0f;

	AFirearmWeaponItem* Firearm = Cast<AFirearmWeaponItem>(Weapon);
	const float ReloadTime = Firearm ? Firearm->GetReloadTime() : 0.0f;
	ReloadAnimationRate = ReloadTime > KINDA_SMALL_NUMBER ? ReloadAnimationLength / ReloadTime : 1.0f;
}

void UPlayerHandsAnimation::NativeUpdateAnimation(float DeltaTimeX)
{
	if (PlayerCharacter && PlayerCharacter->GetWeaponItem() && !PlayerCharacter->GetIsDead())
	{
		UpdateMovingMode();
		UpdateSpeed();
		UpdateWeaponHoldState();
	}
}

void UPlayerHandsAnimation::UpdateMovingMode()
{
	MovingMode = PlayerCharacter->GetMovingMode();
}

void UPlayerHandsAnimation::UpdateSpeed()
{
	Speed = PlayerCharacter->GetHorizontalVelocity().Size();
}

void UPlayerHandsAnimation::UpdateWeaponHoldState()
{
	WeaponHoldState = PlayerCharacter->GetWeaponHoldState();
}

void UPlayerHandsAnimation::PlayAttackAnimation(bool PrimaryAnimation)
{
	if (PrimaryAnimation)
	{
		FireMontage = PlaySlotAnimationAsDynamicMontage(FireAnimation, FName("DefaultSlot"), 0.1f, 0.1f);
	}
	else
	{
		FireMontage = PlaySlotAnimationAsDynamicMontage(SecondaryFireAnimation, FName("DefaultSlot"), 0.1f, 0.1f);
	}
}

void UPlayerHandsAnimation::StopAttackAnimation()
{
	if (FireMontage)
	{
		Montage_Stop(0.1f, FireMontage);
		FireMontage = nullptr;
	}
}

void UPlayerHandsAnimation::OnWeaponDrawFinished()
{
	if (PlayerCharacter && PlayerCharacter->GetWeaponItem() && !PlayerCharacter->GetIsDead())
	{
		PlayerCharacter->OnWeaponDrawFinished();
	}
}

void UPlayerHandsAnimation::OnWeaponHolster()
{
	if (PlayerCharacter && PlayerCharacter->GetWeaponItem() && !PlayerCharacter->GetIsDead())
	{
		PlayerCharacter->OnWeaponHolsterFinished();
	}
}