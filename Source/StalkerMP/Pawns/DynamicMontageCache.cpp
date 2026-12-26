// Fill out your copyright notice in the Description page of Project Settings.

#include "StalkerMP/Pawns/DynamicMontageCache.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"

UAnimMontage* FDynamicMontageCache::FindOrCreate(
	UAnimSequenceBase* Asset,
	FName SlotNodeName,
	float BlendInTime,
	float BlendOutTime,
	int32 LoopCount,
	float BlendOutTriggerTime)
{
	if (!Asset || !Asset->GetSkeleton() || SlotNodeName == NAME_None)
	{
		return nullptr;
	}

	FDynamicMontageKey Key;
	Key.Asset = Asset;
	Key.SlotNodeName = SlotNodeName;
	Key.BlendInTime = FDynamicMontageKey::NormalizeZero(BlendInTime);
	Key.BlendOutTime = FDynamicMontageKey::NormalizeZero(BlendOutTime);
	Key.LoopCount = LoopCount;
	Key.BlendOutTriggerTime = FDynamicMontageKey::NormalizeZero(BlendOutTriggerTime);

	if (const TObjectPtr<UAnimMontage>* Found = CachedMontages.Find(Key))
	{
		if (IsValid(*Found))
		{
			return Found->Get();
		}
	}

	UAnimMontage* NewMontage = UAnimMontage::CreateSlotAnimationAsDynamicMontage(
		Asset,
		SlotNodeName,
		Key.BlendInTime,
		Key.BlendOutTime,
		1.0f,
		Key.LoopCount,
		Key.BlendOutTriggerTime,
		0.0f);

	if (NewMontage)
	{
		CachedMontages.Add(Key, NewMontage);
	}

	return NewMontage;
}

UAnimMontage* FDynamicMontageCache::PlayCachedSlotAnimation(
	UAnimInstance& AnimInstance,
	UAnimSequenceBase* Asset,
	FName SlotNodeName,
	float BlendInTime,
	float BlendOutTime,
	float InPlayRate,
	int32 LoopCount,
	float BlendOutTriggerTime,
	float InTimeToStartMontageAt,
	bool bStopAllMontages)
{
	UAnimMontage* Montage = FindOrCreate(
		Asset,
		SlotNodeName,
		BlendInTime,
		BlendOutTime,
		LoopCount,
		BlendOutTriggerTime);

	if (!Montage)
	{
		return nullptr;
	}

	const float PlayTime = AnimInstance.Montage_Play(
		Montage,
		InPlayRate,
		EMontagePlayReturnType::MontageLength,
		InTimeToStartMontageAt,
		bStopAllMontages);

	return PlayTime > 0.0f ? Montage : nullptr;
}
