#pragma once

#include "CoreMinimal.h"
#include "StalkerMP/UI/GameMenu/Settings/SettingsListPanel.h"
#include "VideoSettingsUI.generated.h"

class UStalkerGameUserSettings;

UCLASS()
class STALKERMP_API UVideoSettingsUI : public USettingsListPanel
{
	GENERATED_BODY()

protected:
	virtual void BuildSettingItems() override;
	virtual void SyncFromSettings() override;

private:
	void RebuildAvailableResolutions();
	void ApplyPendingDisplaySettings();
	void ApplyNonResolutionChange(UStalkerGameUserSettings& Settings);

	int32 PendingWindowMode = 1;
	FIntPoint PendingResolution = FIntPoint(1920, 1080);
	TArray<FIntPoint> AvailableResolutions;

	UPROPERTY(Transient)
	TObjectPtr<USettingItemDiscrete> ResolutionItem;

	UPROPERTY(Transient)
	TObjectPtr<USettingItemDiscrete> OverallPresetItem;
};
