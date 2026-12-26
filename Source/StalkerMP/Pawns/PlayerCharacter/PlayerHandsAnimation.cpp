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
	bHasValidHandsSnapshot = false;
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

void UPlayerHandsAnimation::NativeUninitializeAnimation()
{
	DynamicMontageCache.Reset();
	FireMontage = nullptr;
	bHasValidHandsSnapshot = false;

	Super::NativeUninitializeAnimation();
}

void UPlayerHandsAnimation::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	bHasValidHandsSnapshot = IsValid(PlayerCharacter)
		&& PlayerCharacter->GetWeaponItem() != nullptr
		&& !PlayerCharacter->GetIsDead();

	if (!bHasValidHandsSnapshot)
	{
		return;
	}

	SnapshotMovingMode = PlayerCharacter->GetMovingMode();
	SnapshotHorizontalVelocity = PlayerCharacter->GetHorizontalVelocity();
	SnapshotWeaponHoldState = PlayerCharacter->GetWeaponHoldState();
}

void UPlayerHandsAnimation::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);

	if (!bHasValidHandsSnapshot)
	{
		return;
	}

	MovingMode = SnapshotMovingMode;
	Speed = SnapshotHorizontalVelocity.Size();
	WeaponHoldState = SnapshotWeaponHoldState;
}

void UPlayerHandsAnimation::UpdateWeaponHoldState()
{
	if (IsValid(PlayerCharacter))
	{
		WeaponHoldState = PlayerCharacter->GetWeaponHoldState();
	}
}

void UPlayerHandsAnimation::PlayAttackAnimation(bool PrimaryAnimation)
{
	UAnimSequenceBase* AttackAnimation = PrimaryAnimation ? FireAnimation.Get() : SecondaryFireAnimation.Get();
	FireMontage = DynamicMontageCache.PlayCachedSlotAnimation(*this, AttackAnimation, FName("DefaultSlot"), 0.1f, 0.1f);
}

void UPlayerHandsAnimation::StopAttackAnimation()
{
	if (FireMontage)
	{
		Montage_Stop(0.1f, FireMontage);
		FireMontage = nullptr;
	}
}

// Saved animation Blueprints still send these cosmetic notifies. A notify may be
// skipped, replayed or arrive after a swap, so it cannot change gameplay state.
void UPlayerHandsAnimation::OnWeaponDrawFinished()
{
	UpdateWeaponHoldState();
}

void UPlayerHandsAnimation::OnWeaponHolster()
{
	UpdateWeaponHoldState();
}
