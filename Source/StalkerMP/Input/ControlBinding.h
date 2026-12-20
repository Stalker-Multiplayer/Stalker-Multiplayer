#pragma once

#include "CoreMinimal.h"
#include "Framework/Commands/InputChord.h"
#include "StalkerMP/DataClasses/GlobalEnums.h"

class UPlayerInput;
class UStalkerMPGameInstance;

// Shared by character, spectator and controller. Names also identify existing Controls.cfg entries.
namespace StalkerInput
{
	inline const FName MoveForward(TEXT("MoveForward"));
	inline const FName MoveBackward(TEXT("MoveBackward"));
	inline const FName StrafeLeft(TEXT("StrafeLeft"));
	inline const FName StrafeRight(TEXT("StrafeRight"));
	inline const FName TurnRight(TEXT("TurnRight"));
	inline const FName LookUp(TEXT("LookUp"));
	inline const FName Sprint(TEXT("Sprint"));
	inline const FName Walk(TEXT("Walk"));
	inline const FName Jump(TEXT("Jump"));
	inline const FName Crouch(TEXT("Crouch"));
	inline const FName FirePrimary(TEXT("FirePrimary"));
	inline const FName FireSecondary(TEXT("FireSecondary"));
	inline const FName Reload(TEXT("Reload"));
	inline const FName SwitchFireMode(TEXT("SwitchFireMode"));
	inline const FName ToggleInventory(TEXT("ToggleInventory"));
	inline const FName PickWeapon1(TEXT("PickWeapon1"));
	inline const FName PickWeapon2(TEXT("PickWeapon2"));
	inline const FName PickWeapon3(TEXT("PickWeapon3"));
	inline const FName UseBandage(TEXT("UseBandage"));
	inline const FName UseFirstAidKit(TEXT("UseFirstAidKit"));
	inline const FName Action(TEXT("Action"));
	inline const FName ToggleMap(TEXT("ToggleMap"));
	inline const FName ToggleFlashlight(TEXT("ToggleFlashlight"));
	inline const FName ThrowBolt(TEXT("ThrowBolt"));
	inline const FName Menu(TEXT("Menu"));
	inline const FName MouseWheelUp(TEXT("MouseWheelUp"));
	inline const FName MouseWheelDown(TEXT("MouseWheelDown"));
}

struct FControlBinding
{
	EPlayerAction Action;
	FName Name;
	FKey DefaultKey;
	float AxisScale = 0.f;
	bool bBindAction = true;

	static const TArray<FControlBinding>& All();
	static void ApplyAll(UPlayerInput& Input, UStalkerMPGameInstance& Settings);

	FInputChord ReadKey(UStalkerMPGameInstance& Settings, bool bSecondary) const;
	void StoreKeys(UStalkerMPGameInstance& Settings, const FInputChord& Primary, const FInputChord& Secondary) const;
	void Apply(UPlayerInput& Input, const FInputChord& Primary, const FInputChord& Secondary) const;
};
