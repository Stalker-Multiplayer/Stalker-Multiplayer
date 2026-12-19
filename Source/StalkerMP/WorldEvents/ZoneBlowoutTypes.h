#pragma once

#include "CoreMinimal.h"
#include "ZoneBlowoutTypes.generated.h"

UENUM(BlueprintType)
enum class EZoneBlowoutPhase : uint8
{
	Calm,
	Warning,
	Active,
	Aftermath
};

USTRUCT(BlueprintType)
struct STALKERMP_API FZoneBlowoutState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Blowout")
	EZoneBlowoutPhase Phase = EZoneBlowoutPhase::Calm;

	UPROPERTY(BlueprintReadOnly, Category = "Blowout")
	int32 EventNumber = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Blowout")
	float PhaseEndServerTime = 0.f;

	bool operator==(const FZoneBlowoutState& Other) const = default;
};
