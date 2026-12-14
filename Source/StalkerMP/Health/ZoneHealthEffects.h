#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "NativeGameplayTags.h"
#include "ZoneHealthEffects.generated.h"

namespace ZoneHealth
{
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Healing);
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
