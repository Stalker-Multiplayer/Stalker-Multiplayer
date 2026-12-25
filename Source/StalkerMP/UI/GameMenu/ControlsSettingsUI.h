#pragma once

#include "CoreMinimal.h"
#include "Framework/Commands/InputChord.h"
#include "StalkerMP/UI/GameMenu/Settings/SettingsListPanel.h"
#include "ControlsSettingsUI.generated.h"

class UEnhancedInputUserSettings;

UCLASS()
class STALKERMP_API UControlsSettingsUI : public USettingsListPanel
{
	GENERATED_BODY()

protected:
	virtual void BuildSettingItems() override;

private:
	UEnhancedInputUserSettings* ResolveInputUserSettings() const;
	void UpdateKeyBinding(FName MappingName, FInputChord Primary, FInputChord Secondary);
	void ResetKeyBindingsToDefault();
};
