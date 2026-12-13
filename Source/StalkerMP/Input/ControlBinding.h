#pragma once

#include "CoreMinimal.h"
#include "Framework/Commands/InputChord.h"
#include "StalkerMP/DataClasses/GlobalEnums.h"

class UInputSettings;
class UStalkerMPGameInstance;

struct FControlBinding
{
	EPlayerAction Action;
	FName Name;
	FKey DefaultKey;
	float AxisScale = 0.f;
	bool bBindAction = true;

	static const TArray<FControlBinding>& All();

	FInputChord ReadKey(UStalkerMPGameInstance& Settings, bool bSecondary) const;
	void StoreKeys(UStalkerMPGameInstance& Settings, const FInputChord& Primary, const FInputChord& Secondary) const;
	void Apply(UInputSettings& Input, const FInputChord& Primary, const FInputChord& Secondary) const;
};
