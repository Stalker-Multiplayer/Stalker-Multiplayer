#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GameplayEffectExecutionCalculation.h"
#include "ZoneHazardEffects.generated.h"

UCLASS()
class STALKERMP_API UZoneRadiationExecution : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()

public:
	UZoneRadiationExecution();

	virtual void Execute_Implementation(
		const FGameplayEffectCustomExecutionParameters& ExecutionParams,
		FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};

UCLASS()
class STALKERMP_API UZoneRadiationSicknessExecution : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()

public:
	static constexpr float DamagePerRadiationPoint = 0.1f;
	static constexpr float NaturalDecayPerTick = 2.0f;

	UZoneRadiationSicknessExecution();

	virtual void Execute_Implementation(
		const FGameplayEffectCustomExecutionParameters& ExecutionParams,
		FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};

UCLASS(Blueprintable)
class STALKERMP_API UZoneRadiationEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UZoneRadiationEffect();
};

UCLASS(NotBlueprintable)
class STALKERMP_API UZoneRadiationSicknessEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UZoneRadiationSicknessEffect();
};

UCLASS(NotBlueprintable)
class STALKERMP_API UZoneAntiradEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UZoneAntiradEffect();
};

UCLASS(Blueprintable)
class STALKERMP_API UZoneArmorResistanceEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UZoneArmorResistanceEffect();
};

UCLASS(Blueprintable)
class STALKERMP_API UZoneElectroDischargeEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UZoneElectroDischargeEffect();
};
