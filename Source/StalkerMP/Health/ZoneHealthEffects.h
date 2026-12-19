#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "ZoneHealthEffects.generated.h"

namespace ZoneHealth
{
	inline const FNativeGameplayTag& Damage = ZoneGameplayTags::Data_Damage;
	inline const FNativeGameplayTag& Healing = ZoneGameplayTags::Data_Healing;
}

UCLASS(NotBlueprintable)
class UZoneDamageEffect final : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UZoneDamageEffect();
};

UCLASS(NotBlueprintable)
class UZoneHealEffect final : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UZoneHealEffect();
};
