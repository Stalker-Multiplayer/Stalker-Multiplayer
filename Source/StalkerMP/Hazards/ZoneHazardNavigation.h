#pragma once

#include "CoreMinimal.h"
#include "NavAreas/NavArea.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "ZoneHazardNavigation.generated.h"

UCLASS()
class STALKERMP_API UZoneHazardNavArea : public UNavArea
{
	GENERATED_BODY()

public:
	UZoneHazardNavArea();
};

UCLASS()
class STALKERMP_API UZoneHazardNavFilter : public UNavigationQueryFilter
{
	GENERATED_BODY()

public:
	UZoneHazardNavFilter();
};
