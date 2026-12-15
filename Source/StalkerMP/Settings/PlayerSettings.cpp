#include "PlayerSettings.h"

#include "StalkerMP/StalkerMPGameInstance.h"

float FPlayerFloatSetting::Normalize(float Value) const
{
	if (!FMath::IsFinite(Value))
	{
		return DefaultValue;
	}
	// A negative axis sensitivity inverts the input. HUD dimensions and volume are non-negative.
	return Group == ESettingsType::Controls ? Value : FMath::Max(Value, 0.f);
}

float FPlayerFloatSetting::Read(UStalkerMPGameInstance& Settings) const
{
	return Normalize(Settings.GetFloatSettingValue(Group, Key, DefaultValue));
}

int32 StalkerSettings::ReadMinimapSize(UStalkerMPGameInstance& Settings)
{
	return FMath::Max(Settings.GetIntSettingValue(ESettingsType::General, MinimapSizeKey, 250), 0);
}

bool StalkerSettings::IsUIHidden(UStalkerMPGameInstance& Settings)
{
	return Settings.GetIntSettingValue(ESettingsType::General, HideUIKey, 0) > 0;
}
