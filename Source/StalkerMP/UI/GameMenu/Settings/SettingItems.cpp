#include "SettingItems.h"

FText USettingItemScalar::FormatValue(float Value) const
{
	FNumberFormattingOptions Options;
	if (bIsInteger)
	{
		Options.MinimumFractionalDigits = 0;
		Options.MaximumFractionalDigits = 0;
		Value = FMath::RoundToFloat(Value);
	}
	else
	{
		Options.MinimumFractionalDigits = 0;
		Options.MaximumFractionalDigits = MaxFractionalDigits;
	}
	Options.UseGrouping = false;

	const FText NumberText = FText::AsNumber(Value, &Options);
	if (UnitSuffix.IsEmpty())
	{
		return NumberText;
	}
	return FText::Format(NSLOCTEXT("StalkerSettings", "ScalarWithUnit", "{0}{1}"), NumberText, UnitSuffix);
}
