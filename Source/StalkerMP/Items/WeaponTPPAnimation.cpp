// Fill out your copyright notice in the Description page of Project Settings.

#include "WeaponTPPAnimation.h"

#include "StalkerMP/Items/BaseWeaponItem.h"

#include "Animation/AnimMontage.h"


void UWeaponTPPAnimation::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	Weapon = Cast<ABaseWeaponItem>(GetOwningActor());
	bHasValidWeaponSnapshot = false;
	bHasCachedAnimState = false;
}

void UWeaponTPPAnimation::NativeUninitializeAnimation()
{
	DynamicMontageCache.Reset();
	FireMontage = nullptr;
	bHasValidWeaponSnapshot = false;
	bHasCachedAnimState = false;

	Super::NativeUninitializeAnimation();
}

void UWeaponTPPAnimation::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	bHasValidWeaponSnapshot = IsValid(Weapon);
	if (!bHasValidWeaponSnapshot)
	{
		return;
	}

	SnapshotAnimState = Weapon->GetAnimState();
}

void UWeaponTPPAnimation::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);

	if (!bHasValidWeaponSnapshot)
	{
		return;
	}

	if (bHasCachedAnimState && SnapshotAnimState == LastAnimState)
	{
		return;
	}

	AnimState = SnapshotAnimState;
	LastAnimState = SnapshotAnimState;
	bHasCachedAnimState = true;

	switch (AnimState)
	{
	case EWeaponAnimState::OnGround:
		CurrentTranslation = DefaultTranslation;
		CurrentRotation = DefaultRotation;
		break;
	case EWeaponAnimState::Hold:
	case EWeaponAnimState::Reloading:
		CurrentTranslation = HoldTranslation;
		CurrentRotation = HoldRotation + DefaultRotation;
		break;
	}
}

void UWeaponTPPAnimation::PlayAttackAnimation()
{
	FireMontage = DynamicMontageCache.PlayCachedSlotAnimation(*this, FireAnimation, FName("DefaultSlot"), 0.0f, 0.0f);
}

void UWeaponTPPAnimation::StopAttackAnimation()
{
	if (FireMontage)
	{
		Montage_Stop(0, FireMontage);
		FireMontage = nullptr;
	}
}
