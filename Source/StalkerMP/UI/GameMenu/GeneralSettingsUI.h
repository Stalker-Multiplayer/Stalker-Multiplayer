#pragma once

#include "CoreMinimal.h"
#include "StalkerMP/UI/GameMenu/Settings/SettingsListPanel.h"
#include "GeneralSettingsUI.generated.h"

UCLASS()
class STALKERMP_API UGeneralSettingsUI : public USettingsListPanel
{
	GENERATED_BODY()

protected:
	virtual void BuildSettingItems() override;
};
