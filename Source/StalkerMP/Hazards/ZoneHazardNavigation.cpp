#include "ZoneHazardNavigation.h"

UZoneHazardNavArea::UZoneHazardNavArea()
{
	DefaultCost = 20.f;
	FixedAreaEnteringCost = 50.f;
	DrawColor = FColor(220, 140, 20);
}

UZoneHazardNavFilter::UZoneHazardNavFilter()
{
	FNavigationFilterArea HazardArea;
	HazardArea.AreaClass = UZoneHazardNavArea::StaticClass();
	HazardArea.TravelCostOverride = 25.f;
	HazardArea.EnteringCostOverride = 60.f;
	HazardArea.bOverrideTravelCost = true;
	HazardArea.bOverrideEnteringCost = true;
	Areas.Add(HazardArea);
}
