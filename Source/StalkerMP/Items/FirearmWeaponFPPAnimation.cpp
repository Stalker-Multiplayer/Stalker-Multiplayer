// Fill out your copyright notice in the Description page of Project Settings.

#include "FirearmWeaponFPPAnimation.h"

#include "StalkerMP/Items/FirearmWeaponItem.h"


void UFirearmWeaponFPPAnimation::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	FirearmWeapon = Cast<AFirearmWeaponItem>(Weapon);
	if (IsValid(FirearmWeapon))
	{
		const float ReloadTime = FirearmWeapon->GetReloadTime();
		if (ReloadTime > KINDA_SMALL_NUMBER)
		{
			ReloadAnimationRate = ReloadAnimationLength / ReloadTime;
		}
	}
}

void UFirearmWeaponFPPAnimation::NativeUpdateAnimation(float DeltaTimeX)
{
	Super::NativeUpdateAnimation(DeltaTimeX);

	if (IsValid(FirearmWeapon))
	{
		UpdateIsReloading();
	}
}

void UFirearmWeaponFPPAnimation::UpdateIsReloading()
{
	if (IsValid(FirearmWeapon))
	{
		IsReloading = FirearmWeapon->GetIsReloading();
	}
}

void UFirearmWeaponFPPAnimation::PlayReloadSound()
{
	if (IsValid(FirearmWeapon))
	{
		FirearmWeapon->PlayReloadSound();
	}
}
