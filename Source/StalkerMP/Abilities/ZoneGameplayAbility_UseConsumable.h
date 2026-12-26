#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "ZoneGameplayAbility_UseConsumable.generated.h"

class ABaseItem;
class UInventoryComponent;
class USoundBase;

/**
 * Server-authoritative GAS ability for timed consumable use (medkits, bandages, antirads).
 * Handles optional weapon holster delay, replicated FItemUseState progress/audio,
 * inventory revision/ownership guards, and automatic cancellation on sprint or death.
 */
UCLASS()
class STALKERMP_API UZoneGameplayAbility_UseConsumable : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UZoneGameplayAbility_UseConsumable();

protected:
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled) override;

private:
	UFUNCTION()
	void OnHolsterFinished();

	UFUNCTION()
	void OnUseDelayFinished();

	void StartUsePhase();
	void OnInventoryContentsChanged();
	void OnBlockingTagChanged(const FGameplayTag Tag, int32 NewCount);
	bool IsConsumableStillValid() const;
	void UnbindListeners();

	TWeakObjectPtr<ABaseItem> TargetItem;
	TWeakObjectPtr<UInventoryComponent> ObservedInventory;
	TWeakObjectPtr<USoundBase> PendingUseSound;
	TWeakObjectPtr<USoundBase> PendingAfterUseSound;

	uint32 StartInventoryRevision = 0;
	float UseDuration = 0.f;
	bool bCompletingUse = false;

	FDelegateHandle InventoryChangedHandle;
	FDelegateHandle SprintTagHandle;
	FDelegateHandle DeadTagHandle;
};
