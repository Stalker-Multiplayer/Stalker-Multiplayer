// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "StalkerMP/Pawns/DynamicMontageCache.h"

#include "Animation/AnimInstance.h"
#include "WeaponFPPAnimation.generated.h"

class ABaseWeaponItem;

/**
 * 
 */
UCLASS()
class STALKERMP_API UWeaponFPPAnimation : public UAnimInstance
{
	GENERATED_BODY()


// ------------------------------------------------------------------------- Function Overrides --------------------------------------------------------------------------

public:

	virtual void NativeInitializeAnimation() override;
	virtual void NativeUninitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;



// ------------------------------------------------------------------------- Properties --------------------------------------------------------------------------

protected:

	UPROPERTY(Transient)
		TObjectPtr<UAnimMontage> FireMontage;

	UPROPERTY(Transient)
		FDynamicMontageCache DynamicMontageCache;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<UAnimSequenceBase> FireAnimation;

	UPROPERTY(BlueprintReadOnly)
		TObjectPtr<ABaseWeaponItem> Weapon;


// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

public:

	UFUNCTION(BlueprintCallable)
		void PlayAttackAnimation();

	UFUNCTION(BlueprintCallable)
		void StopAttackAnimation();


};