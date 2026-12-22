#pragma once

#include "CoreMinimal.h"
#include "StalkerMP/UI/GameMenu/Settings/SettingsListPanel.h"
#include "SoundSettingsUI.generated.h"

UCLASS()
class STALKERMP_API USoundSettingsUI : public USettingsListPanel
{
	GENERATED_BODY()

protected:
	virtual void BuildSettingItems() override;
};
