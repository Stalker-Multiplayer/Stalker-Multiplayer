// Fill out your copyright notice in the Description page of Project Settings.

#include "FirearmWeaponFPPAnimation.h"

#include "StalkerMP/Items/FirearmWeaponItem.h"


void UFirearmWeaponFPPAnimation::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	FirearmWeapon = Cast<AFirearmWeaponItem>(Weapon);
	bHasValidFirearmSnapshot = false;
	if (IsValid(FirearmWeapon))
	{
		const float ReloadTime = FirearmWeapon->GetReloadTime();
		if (ReloadTime > KINDA_SMALL_NUMBER)
		{
			ReloadAnimationRate = ReloadAnimationLength / ReloadTime;
		}
	}
}

void UFirearmWeaponFPPAnimation::NativeUninitializeAnimation()
{
	bHasValidFirearmSnapshot = false;

	Super::NativeUninitializeAnimation();
}

void UFirearmWeaponFPPAnimation::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	bHasValidFirearmSnapshot = IsValid(FirearmWeapon);
	if (!bHasValidFirearmSnapshot)
	{
		return;
	}

	SnapshotIsReloading = FirearmWeapon->GetIsReloading();
}

void UFirearmWeaponFPPAnimation::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);

	if (!bHasValidFirearmSnapshot)
	{
		return;
	}

	IsReloading = SnapshotIsReloading;
}

void UFirearmWeaponFPPAnimation::PlayReloadSound()
{
	if (IsValid(FirearmWeapon))
	{
		FirearmWeapon->PlayReloadSound();
	}
}
