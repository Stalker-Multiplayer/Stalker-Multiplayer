// Fill out your copyright notice in the Description page of Project Settings.

#include "WeaponFPPAnimation.h"

#include "StalkerMP/Items/BaseWeaponItem.h"

#include "Animation/AnimMontage.h"


void UWeaponFPPAnimation::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	Weapon = Cast<ABaseWeaponItem>(GetOwningActor());
}

void UWeaponFPPAnimation::NativeUninitializeAnimation()
{
	DynamicMontageCache.Reset();
	FireMontage = nullptr;

	Super::NativeUninitializeAnimation();
}

void UWeaponFPPAnimation::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
}

void UWeaponFPPAnimation::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);
}

void UWeaponFPPAnimation::PlayAttackAnimation()
{
	FireMontage = DynamicMontageCache.PlayCachedSlotAnimation(*this, FireAnimation, FName("DefaultSlot"), 0.0f, 0.0f);
}

void UWeaponFPPAnimation::StopAttackAnimation()
{
	if (FireMontage)
	{
		Montage_Stop(0, FireMontage);
		FireMontage = nullptr;
	}
}