// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "StalkerMP/Items/BaseStackableItem.h"

#include "MedicineItem.generated.h"

/**
 * 
 */
UCLASS()
class STALKERMP_API AMedicineItem : public ABaseStackableItem
{
	GENERATED_BODY()




// ------------------------------------------------------------------------- Function Overrides --------------------------------------------------------------------------

protected:

	virtual void AddItemDetailArguments(FFormatNamedArguments& Args) const override;
	virtual void AfterUse() override;


public:
	// Sets default values for this actor's properties
	AMedicineItem();

	void Server_Use_Implementation() override;





// ------------------------------------------------------------------------- Properties --------------------------------------------------------------------------

protected:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		float HealAmount = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "0.0"))
		float RadiationRemoval = 0.0f;

public:
	void SetHealAmount(float NewAmount) { HealAmount = FMath::Max(0.0f, NewAmount); }
	void SetRadiationRemoval(float NewAmount) { RadiationRemoval = FMath::Max(0.0f, NewAmount); }

private:
	bool bCompletingUse = false;

};
