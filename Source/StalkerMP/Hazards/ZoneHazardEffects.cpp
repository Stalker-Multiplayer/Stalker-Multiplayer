#include "ZoneHazardEffects.h"

#include "GameplayEffectComponents/AssetTagsGameplayEffectComponent.h"
#include "GameplayEffectComponents/TargetTagRequirementsGameplayEffectComponent.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Health/ZoneHealthSet.h"

UZoneRadiationEffect::UZoneRadiationEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	Period = 1.0f;
	bExecutePeriodicEffectOnApplication = true;

	FSetByCallerFloat DamageAmount;
	DamageAmount.DataTag = ZoneGameplayTags::Data_Damage;

	FGameplayModifierInfo DamageModifier;
	DamageModifier.Attribute = UZoneHealthSet::GetDamageAttribute();
	DamageModifier.ModifierOp = EGameplayModOp::AddBase;
	DamageModifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(DamageAmount);
	Modifiers.Add(DamageModifier);

	UAssetTagsGameplayEffectComponent* AssetTags = CreateDefaultSubobject<UAssetTagsGameplayEffectComponent>(TEXT("AssetTags"));
	GEComponents.Add(AssetTags);
	FInheritedTagContainer AssetTagChanges = AssetTags->GetConfiguredAssetTagChanges();
	AssetTagChanges.AddTag(ZoneGameplayTags::Hazard_Radiation);
	AssetTags->SetAndApplyAssetTagChanges(AssetTagChanges);

	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("TargetTags"));
	GEComponents.Add(TargetTags);
	FInheritedTagContainer TargetTagChanges = TargetTags->GetConfiguredTargetTagChanges();
	TargetTagChanges.AddTag(ZoneGameplayTags::State_Hazard_Radiation);
	TargetTags->SetAndApplyTargetTagChanges(TargetTagChanges);

	UTargetTagRequirementsGameplayEffectComponent* Requirements = CreateDefaultSubobject<UTargetTagRequirementsGameplayEffectComponent>(TEXT("TagRequirements"));
	GEComponents.Add(Requirements);
	Requirements->ApplicationTagRequirements.IgnoreTags.AddTag(ZoneGameplayTags::Immunity_Hazard_Radiation);
	Requirements->OngoingTagRequirements.IgnoreTags.AddTag(ZoneGameplayTags::Immunity_Hazard_Radiation);
}
