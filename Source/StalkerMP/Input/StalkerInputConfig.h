#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "InputCoreTypes.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "StalkerInputConfig.generated.h"

class UInputAction;
class UInputMappingContext;
class UStalkerMPGameInstance;

namespace StalkerInputMappingNames
{
	inline const FName MoveForward(TEXT("MoveForward"));
	inline const FName MoveBackward(TEXT("MoveBackward"));
	inline const FName StrafeLeft(TEXT("StrafeLeft"));
	inline const FName StrafeRight(TEXT("StrafeRight"));
	inline const FName Jump(TEXT("Jump"));
	inline const FName Crouch(TEXT("Crouch"));
	inline const FName Sprint(TEXT("Sprint"));
	inline const FName Walk(TEXT("Walk"));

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
}

struct FStalkerMappableActionInfo
{
	FName MappingName;
	FText DisplayName;
	FText DisplayCategory;
	FKey DefaultKey;
};

/**
 * Central UE 5.9 Enhanced Input configuration asset (DA_StalkerInputConfig).
 * Holds all Input Mapping Contexts and Input Actions shared by ABasePlayerController,
 * APlayerCharacter, ASpectator, UDevToolsComponent, and UControlsSettingsUI.
 */
UCLASS(BlueprintType)
class STALKERMP_API UStalkerInputConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* DefaultAssetPath = TEXT("/Game/Input/DA_StalkerInputConfig.DA_StalkerInputConfig");

	static constexpr int32 PriorityCore = 0;
	static constexpr int32 PriorityMovement = 10;
	static constexpr int32 PriorityPawn = 20;
	static constexpr int32 PriorityDevTools = 50;

	/** Resolves the project's DA_StalkerInputConfig asset (usable from both Blueprints and pure C++/tests). */
	static const UStalkerInputConfig* Get();

	/** Canonical list of all 22 player-rebindable actions in UI display order. */
	static const TArray<FStalkerMappableActionInfo>& GetOrderedMappableActions();

	/** Registers all player-facing mapping contexts (Core, Movement, Character, Spectator) with Enhanced Input User Settings. */
	void RegisterUserSettingsContexts(UEnhancedInputUserSettings& UserSettings) const;

	/** Read-only query for the currently bound key in a slot (never mutates user settings). */
	static FKey GetBoundKey(const UEnhancedInputUserSettings& UserSettings, FName MappingName, EPlayerMappableKeySlot Slot);

	/** Updates primary and secondary key slots for a mapping name, applies, and optionally persists to disk. */
	static bool SetBoundKeys(UEnhancedInputUserSettings& UserSettings, FName MappingName, const FKey& PrimaryKey, const FKey& SecondaryKey, bool bSaveToDisk = true);

	/** Resets all bindings in the active profile back to IMC defaults. */
	static bool ResetAllBindingsToDefault(UEnhancedInputUserSettings& UserSettings, bool bSaveToDisk = true);

	/** One-time import of custom keybindings from legacy Controls.cfg into UEnhancedInputUserSettings. */
	static bool ImportLegacyControlsCfg(UEnhancedInputUserSettings& UserSettings, UStalkerMPGameInstance& LegacySettings, bool bSaveToDisk = true);

	// Mapping Contexts

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Contexts")
	TObjectPtr<UInputMappingContext> IMC_Core;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Contexts")
	TObjectPtr<UInputMappingContext> IMC_Movement;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Contexts")
	TObjectPtr<UInputMappingContext> IMC_Character;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Contexts")
	TObjectPtr<UInputMappingContext> IMC_Spectator;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Contexts")
	TObjectPtr<UInputMappingContext> IMC_DevTools;

	// Core Actions (ABasePlayerController)

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Core")
	TObjectPtr<UInputAction> IA_Menu;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Core")
	TObjectPtr<UInputAction> IA_MouseWheelUp;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Core")
	TObjectPtr<UInputAction> IA_MouseWheelDown;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Core")
	TObjectPtr<UInputAction> IA_ToggleMap;

	// Movement Actions (shared by APlayerCharacter and ASpectator)

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Movement")
	TObjectPtr<UInputAction> IA_Look;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Movement")
	TObjectPtr<UInputAction> IA_MoveForward;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Movement")
	TObjectPtr<UInputAction> IA_MoveBackward;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Movement")
	TObjectPtr<UInputAction> IA_StrafeLeft;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Movement")
	TObjectPtr<UInputAction> IA_StrafeRight;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Movement")
	TObjectPtr<UInputAction> IA_Jump;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Movement")
	TObjectPtr<UInputAction> IA_Crouch;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Movement")
	TObjectPtr<UInputAction> IA_Sprint;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Movement")
	TObjectPtr<UInputAction> IA_Walk;

	// Character Actions (APlayerCharacter only)

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Character")
	TObjectPtr<UInputAction> IA_FirePrimary;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Character")
	TObjectPtr<UInputAction> IA_FireSecondary;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Character")
	TObjectPtr<UInputAction> IA_Reload;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Character")
	TObjectPtr<UInputAction> IA_SwitchFireMode;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Character")
	TObjectPtr<UInputAction> IA_PickWeapon1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Character")
	TObjectPtr<UInputAction> IA_PickWeapon2;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Character")
	TObjectPtr<UInputAction> IA_PickWeapon3;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Character")
	TObjectPtr<UInputAction> IA_ToggleInventory;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Character")
	TObjectPtr<UInputAction> IA_UseBandage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Character")
	TObjectPtr<UInputAction> IA_UseFirstAidKit;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Character")
	TObjectPtr<UInputAction> IA_ThrowBolt;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Character")
	TObjectPtr<UInputAction> IA_Action;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|Character")
	TObjectPtr<UInputAction> IA_ToggleFlashlight;

	// DevTools Actions (UDevToolsComponent)

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions|DevTools")
	TObjectPtr<UInputAction> IA_ToggleDevTools;
};
