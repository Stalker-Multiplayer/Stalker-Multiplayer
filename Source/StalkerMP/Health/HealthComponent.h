#pragma once

#include "CoreMinimal.h"
#include "ActiveGameplayEffectHandle.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"

class AActor;
class AController;
class UAbilitySystemComponent;
class UDamageType;
class UZoneHealthSet;
struct FOnAttributeChangeData;

// Server entry points for a body. The attribute set is the only store of health.
UCLASS()
class STALKERMP_API UHealthComponent final : public UActorComponent
{
	GENERATED_BODY()

public:
	UHealthComponent();

	DECLARE_DELEGATE_TwoParams(FOutOfHealth, AController*, AActor*);
	FOutOfHealth OnOutOfHealth;

	void InitializeHealth(UAbilitySystemComponent& AbilitySystem, UZoneHealthSet& HealthSet, int32 InitialMaxHealth);
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// Return the actual amount lost or restored. Zero means no change.
	float TryApplyDamage(float Amount, AController* InstigatedBy = nullptr, AActor* DamageCauser = nullptr,
		const UDamageType* DamageType = nullptr);
	float TryHeal(float Amount, AActor* Source = nullptr);
	float TryRemoveRadiation(float Amount, AActor* Source = nullptr);

private:
	enum class EChange { Damage, Healing };
	float Apply(EChange Change, float Amount, AController* InstigatedBy, AActor* Source, const UDamageType* DamageType);
	void HandleOutOfHealth(AController* InstigatedBy, AActor* DamageCauser);
	void HandleRadiationChanged(const FOnAttributeChangeData& Data);
	void UpdateRadiationSicknessEffect(float CurrentRadiation);
	void RemoveRadiationSicknessEffect();

	UPROPERTY(Transient)
	TObjectPtr<UZoneHealthSet> Attributes;

	FDelegateHandle OutOfHealthHandle;
	FDelegateHandle RadiationChangedHandle;
	FActiveGameplayEffectHandle RadiationSicknessHandle;
	TWeakObjectPtr<AController> PendingInstigator;
	uint32 RequestId = 0;
	bool bApplyingChange = false;
};
