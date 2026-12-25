// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseStaticMeshItem.h"
#include "ArmorItem.generated.h"

class UGameplayEffect;
class USkeletalMesh;

/**
 * 
 */
UCLASS()
class STALKERMP_API AArmorItem : public ABaseStaticMeshItem
{
	GENERATED_BODY()
	



// ------------------------------------------------------------------------- Function Overrides --------------------------------------------------------------------------

protected:

	virtual void AddItemDetailArguments(FFormatNamedArguments& Args) const override;


public:
	// Sets default values for this actor's properties
	AArmorItem();




// ------------------------------------------------------------------------- Properties --------------------------------------------------------------------------

protected:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<USkeletalMesh> CharacterMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<USkeletalMesh> FirstPersonMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		float BulletDamageReduction = 0.99f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		bool IncludesHelmet = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		int FallVelocityReduction = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		bool CanRun = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor", meta = (ClampMin = "0.0", ClampMax = "1.0"))
		float RadiationResistance = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor")
		TSubclassOf<UGameplayEffect> PassiveEquipmentEffectClass;




// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

public:

	UFUNCTION(BlueprintCallable)
		USkeletalMesh* GetCharacterMesh() { return CharacterMesh; }

	UFUNCTION(BlueprintCallable)
		USkeletalMesh* GetFirstPersonMesh() { return FirstPersonMesh; }

	UFUNCTION(BlueprintPure)
		float GetBulletDamageReduction(EBodyPart BodyPart);

	UFUNCTION(BlueprintPure)
		int GetFallVelocityReduction() { return FallVelocityReduction; }

	UFUNCTION(BlueprintPure)
		bool GetCanRun() { return CanRun; }

	UFUNCTION(BlueprintPure, Category = "Armor")
		float GetRadiationResistance() const { return RadiationResistance; }

	void SetRadiationResistance(float NewResistance) { RadiationResistance = FMath::Clamp(NewResistance, 0.0f, 1.0f); }

	UFUNCTION(BlueprintPure, Category = "Armor")
		TSubclassOf<UGameplayEffect> GetPassiveEquipmentEffectClass() const { return PassiveEquipmentEffectClass; }

	
	
};
