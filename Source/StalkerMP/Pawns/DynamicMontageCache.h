// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "DynamicMontageCache.generated.h"

class UAnimInstance;
class UAnimMontage;
class UAnimSequenceBase;

USTRUCT()
struct STALKERMP_API FDynamicMontageKey
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UAnimSequenceBase> Asset = nullptr;

	UPROPERTY()
	FName SlotNodeName = NAME_None;

	UPROPERTY()
	float BlendInTime = 0.25f;

	UPROPERTY()
	float BlendOutTime = 0.25f;

	UPROPERTY()
	int32 LoopCount = 1;

	UPROPERTY()
	float BlendOutTriggerTime = -1.0f;

	static float NormalizeZero(float Value)
	{
		return Value == 0.0f ? 0.0f : Value;
	}

	bool operator==(const FDynamicMontageKey& Other) const
	{
		return Asset == Other.Asset
			&& SlotNodeName == Other.SlotNodeName
			&& BlendInTime == Other.BlendInTime
			&& BlendOutTime == Other.BlendOutTime
			&& LoopCount == Other.LoopCount
			&& BlendOutTriggerTime == Other.BlendOutTriggerTime;
	}

	friend uint32 GetTypeHash(const FDynamicMontageKey& Key)
	{
		uint32 Hash = GetTypeHash(Key.Asset);
		Hash = HashCombine(Hash, GetTypeHash(Key.SlotNodeName));
		Hash = HashCombine(Hash, GetTypeHash(Key.BlendInTime));
		Hash = HashCombine(Hash, GetTypeHash(Key.BlendOutTime));
		Hash = HashCombine(Hash, GetTypeHash(Key.LoopCount));
		Hash = HashCombine(Hash, GetTypeHash(Key.BlendOutTriggerTime));
		return Hash;
	}
};

/**
 * Caches transient dynamic UAnimMontage instances per UAnimInstance to eliminate
 * per-shot UObject allocations and GC churn when replaying slot animations.
 */
USTRUCT()
struct STALKERMP_API FDynamicMontageCache
{
	GENERATED_BODY()

private:

	UPROPERTY(Transient)
	TMap<FDynamicMontageKey, TObjectPtr<UAnimMontage>> CachedMontages;

public:

	UAnimMontage* FindOrCreate(
		UAnimSequenceBase* Asset,
		FName SlotNodeName,
		float BlendInTime = 0.25f,
		float BlendOutTime = 0.25f,
		int32 LoopCount = 1,
		float BlendOutTriggerTime = -1.0f);

	UAnimMontage* PlayCachedSlotAnimation(
		UAnimInstance& AnimInstance,
		UAnimSequenceBase* Asset,
		FName SlotNodeName,
		float BlendInTime = 0.25f,
		float BlendOutTime = 0.25f,
		float InPlayRate = 1.0f,
		int32 LoopCount = 1,
		float BlendOutTriggerTime = -1.0f,
		float InTimeToStartMontageAt = 0.0f,
		bool bStopAllMontages = true);

	void Reset()
	{
		CachedMontages.Reset();
	}

	int32 Num() const
	{
		return CachedMontages.Num();
	}
};
