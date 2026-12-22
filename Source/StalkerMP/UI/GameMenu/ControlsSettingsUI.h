#pragma once

#include "CoreMinimal.h"
#include "Framework/Commands/InputChord.h"
#include "StalkerMP/DataClasses/GlobalEnums.h"
#include "StalkerMP/UI/GameMenu/Settings/SettingsListPanel.h"
#include "ControlsSettingsUI.generated.h"

UCLASS()
class STALKERMP_API UControlsSettingsUI : public USettingsListPanel
{
	GENERATED_BODY()

protected:
	virtual void BuildSettingItems() override;

private:
	void UpdateKeyBinding(EPlayerAction PlayerAction, FInputChord Primary, FInputChord Secondary);
	static FText GetActionDisplayName(EPlayerAction Action);
};
