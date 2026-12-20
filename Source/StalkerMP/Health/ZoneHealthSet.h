#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "ZoneHealthSet.generated.h"

class AActor;
class AController;

// The body owns this set for its entire life, including periods without a controller.
UCLASS()
class STALKERMP_API UZoneHealthSet final : public UAttributeSet
{
	GENERATED_BODY()

public:
	DECLARE_MULTICAST_DELEGATE_TwoParams(FOutOfHealth, AController* /*InstigatedBy*/, AActor* /*DamageCauser*/);
	FOutOfHealth OnOutOfHealth;

	static constexpr float MaxRadiation = 100.f;

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UZoneHealthSet, Health)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(Health)
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UZoneHealthSet, MaxHealth)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(MaxHealth)
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UZoneHealthSet, Radiation)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(Radiation)
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UZoneHealthSet, RadiationResistance)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(RadiationResistance)
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UZoneHealthSet, Damage)
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UZoneHealthSet, Healing)

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual bool PreGameplayEffectExecute(FGameplayEffectModCallbackData& Data) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

private:
	void ClampAttribute(const FGameplayAttribute& Attribute, float& Value) const;

	UPROPERTY(ReplicatedUsing = OnRep_Health, meta = (HideFromModifiers))
	FGameplayAttributeData Health;

	UPROPERTY(ReplicatedUsing = OnRep_MaxHealth, meta = (HideFromModifiers))
	FGameplayAttributeData MaxHealth;

	UPROPERTY(ReplicatedUsing = OnRep_Radiation)
	FGameplayAttributeData Radiation;

	UPROPERTY(ReplicatedUsing = OnRep_RadiationResistance)
	FGameplayAttributeData RadiationResistance;

	// Positive, single-use inputs. Neither is part of the replicated state.
	UPROPERTY(Transient)
	FGameplayAttributeData Damage;

	UPROPERTY(Transient)
	FGameplayAttributeData Healing;

	UFUNCTION()
	void OnRep_Health(const FGameplayAttributeData& OldHealth);

	UFUNCTION()
	void OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth);

	UFUNCTION()
	void OnRep_Radiation(const FGameplayAttributeData& OldRadiation);

	UFUNCTION()
	void OnRep_RadiationResistance(const FGameplayAttributeData& OldRadiationResistance);
};
