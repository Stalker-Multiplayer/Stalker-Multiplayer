#include "ZoneHazardEffects.h"

#include "AbilitySystemComponent.h"
#include "GameplayEffectComponents/AssetTagsGameplayEffectComponent.h"
#include "GameplayEffectComponents/TargetTagRequirementsGameplayEffectComponent.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Health/ZoneHealthSet.h"

namespace
{
	struct FZoneRadiationCapture
	{
		FGameplayEffectAttributeCaptureDefinition RadiationResistanceDef;
		FGameplayEffectAttributeCaptureDefinition RadiationDef;

		FZoneRadiationCapture()
			: RadiationResistanceDef(UZoneHealthSet::GetRadiationResistanceAttribute(), EGameplayEffectAttributeCaptureSource::Target, false)
			, RadiationDef(UZoneHealthSet::GetRadiationAttribute(), EGameplayEffectAttributeCaptureSource::Target, false)
		{
		}
	};

	const FZoneRadiationCapture& GetZoneRadiationCapture()
	{
		static FZoneRadiationCapture Capture;
		return Capture;
	}
}

UZoneRadiationExecution::UZoneRadiationExecution()
{
	RelevantAttributesToCapture.Add(GetZoneRadiationCapture().RadiationResistanceDef);
}

void UZoneRadiationExecution::Execute_Implementation(
	const FGameplayEffectCustomExecutionParameters& ExecutionParams,
	FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();

	float RawDose = Spec.GetSetByCallerMagnitude(ZoneGameplayTags::Data_Radiation, false, 0.f);
	if (RawDose <= 0.f)
	{
		RawDose = Spec.GetSetByCallerMagnitude(ZoneGameplayTags::Data_Damage, false, 0.f);
	}
	if (!FMath::IsFinite(RawDose) || RawDose <= 0.f)
	{
		return;
	}

	float Resistance = 0.f;
	FGameplayTagContainer AssetTags;
	Spec.GetAllAssetTags(AssetTags);
	if (AssetTags.HasTag(ZoneGameplayTags::Hazard_Radiation))
	{
		FAggregatorEvaluateParameters EvaluateParameters;
		EvaluateParameters.SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
		EvaluateParameters.TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();
		ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(
			GetZoneRadiationCapture().RadiationResistanceDef,
			EvaluateParameters,
			Resistance);
		Resistance = FMath::Clamp(FMath::IsFinite(Resistance) ? Resistance : 0.f, 0.f, 1.f);
	}

	const float EffectiveDose = RawDose * (1.f - Resistance);
	if (EffectiveDose > 0.f)
	{
		OutExecutionOutput.AddOutputModifier(FGameplayModifierEvaluatedData(
			UZoneHealthSet::GetRadiationAttribute(),
			EGameplayModOp::AddBase,
			EffectiveDose));
	}
}

UZoneRadiationSicknessExecution::UZoneRadiationSicknessExecution()
{
	RelevantAttributesToCapture.Add(GetZoneRadiationCapture().RadiationDef);
}

void UZoneRadiationSicknessExecution::Execute_Implementation(
	const FGameplayEffectCustomExecutionParameters& ExecutionParams,
	FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
	FAggregatorEvaluateParameters EvaluateParameters;
	EvaluateParameters.SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	EvaluateParameters.TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	float Radiation = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(
		GetZoneRadiationCapture().RadiationDef,
		EvaluateParameters,
		Radiation);

	if (!FMath::IsFinite(Radiation) || Radiation <= 0.f)
	{
		return;
	}

	const float Damage = Radiation * DamagePerRadiationPoint;
	if (Damage > 0.f)
	{
		OutExecutionOutput.AddOutputModifier(FGameplayModifierEvaluatedData(
			UZoneHealthSet::GetDamageAttribute(),
			EGameplayModOp::AddBase,
			Damage));
	}

	const UAbilitySystemComponent* TargetASC = ExecutionParams.GetTargetAbilitySystemComponent();
	const bool bInRadiationZone = TargetASC && TargetASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation);
	if (!bInRadiationZone && NaturalDecayPerTick > 0.f)
	{
		OutExecutionOutput.AddOutputModifier(FGameplayModifierEvaluatedData(
			UZoneHealthSet::GetRadiationAttribute(),
			EGameplayModOp::AddBase,
			-NaturalDecayPerTick));
	}
}

UZoneRadiationEffect::UZoneRadiationEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	Period = 1.0f;
	bExecutePeriodicEffectOnApplication = true;

	FGameplayEffectExecutionDefinition Execution;
	Execution.CalculationClass = UZoneRadiationExecution::StaticClass();
	Executions.Add(Execution);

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

UZoneRadiationSicknessEffect::UZoneRadiationSicknessEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	Period = 1.0f;
	bExecutePeriodicEffectOnApplication = false;

	FGameplayEffectExecutionDefinition Execution;
	Execution.CalculationClass = UZoneRadiationSicknessExecution::StaticClass();
	Executions.Add(Execution);
}

UZoneAntiradEffect::UZoneAntiradEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FSetByCallerFloat RemovalAmount;
	RemovalAmount.DataTag = ZoneGameplayTags::Data_RadiationRemoval;

	FGameplayModifierInfo Modifier;
	Modifier.Attribute = UZoneHealthSet::GetRadiationAttribute();
	Modifier.ModifierOp = EGameplayModOp::AddBase;
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(RemovalAmount);
	Modifiers.Add(Modifier);
}

UZoneArmorResistanceEffect::UZoneArmorResistanceEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;

	FSetByCallerFloat ResistanceAmount;
	ResistanceAmount.DataTag = ZoneGameplayTags::Data_RadiationResistance;

	FGameplayModifierInfo Modifier;
	Modifier.Attribute = UZoneHealthSet::GetRadiationResistanceAttribute();
	Modifier.ModifierOp = EGameplayModOp::AddBase;
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(ResistanceAmount);
	Modifiers.Add(Modifier);
}

UZoneElectroDischargeEffect::UZoneElectroDischargeEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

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
	AssetTagChanges.AddTag(ZoneGameplayTags::Hazard_Electro);
	AssetTags->SetAndApplyAssetTagChanges(AssetTagChanges);

	UTargetTagRequirementsGameplayEffectComponent* Requirements = CreateDefaultSubobject<UTargetTagRequirementsGameplayEffectComponent>(TEXT("TagRequirements"));
	GEComponents.Add(Requirements);
	Requirements->ApplicationTagRequirements.IgnoreTags.AddTag(ZoneGameplayTags::Immunity_Hazard_Electro);
}
