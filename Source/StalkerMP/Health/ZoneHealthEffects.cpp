#include "ZoneHealthEffects.h"

#include "ZoneHealthSet.h"

namespace ZoneHealth
{
	UE_DEFINE_GAMEPLAY_TAG(Damage, "Data.Damage");
	UE_DEFINE_GAMEPLAY_TAG(Healing, "Data.Healing");

	static FGameplayModifierInfo MakeModifier(const FGameplayAttribute& Attribute, FGameplayTag Tag)
	{
		FSetByCallerFloat Amount;
		Amount.DataTag = Tag;

		FGameplayModifierInfo Modifier;
		Modifier.Attribute = Attribute;
		Modifier.ModifierOp = EGameplayModOp::AddBase;
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(Amount);
		return Modifier;
	}
}

UZoneDamageEffect::UZoneDamageEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	Modifiers.Add(ZoneHealth::MakeModifier(UZoneHealthSet::GetDamageAttribute(), ZoneHealth::Damage));
}

UZoneHealEffect::UZoneHealEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	Modifiers.Add(ZoneHealth::MakeModifier(UZoneHealthSet::GetHealingAttribute(), ZoneHealth::Healing));
}
