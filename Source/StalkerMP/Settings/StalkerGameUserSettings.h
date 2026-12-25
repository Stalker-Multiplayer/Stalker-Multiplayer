#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "StalkerGameUserSettings.generated.h"

class UStalkerMPGameInstance;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnStalkerVideoSettingsApplied, const UStalkerGameUserSettings&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnStalkerPlayerSettingsChanged, const UStalkerGameUserSettings&);

/**
 * Native UE 5.9 UGameUserSettings subclass for Stalker Multiplayer.
 * Owns display, scalability, Lumen GI/Reflections, Volumetric Clouds, TSR, General HUD, Sound, and mouse sensitivity settings.
 */
UCLASS(config = GameUserSettings, configdonotcheckdefaults)
class STALKERMP_API UStalkerGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	UStalkerGameUserSettings(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Settings")
	static UStalkerGameUserSettings* GetStalkerGameUserSettings();

	// UGameUserSettings interface
	virtual void SetToDefaults() override;
	virtual void ApplyNonResolutionSettings() override;
	virtual void SetOverallScalabilityLevel(int32 Value) override;
	virtual int32 GetOverallScalabilityLevel() const override;
	// ~UGameUserSettings interface

	/** Applies display + non-resolution settings safely (skipping display mode changes in PIE). */
	void ApplyAllSettings(UWorld* World, bool bCheckForCommandLineOverrides, bool bSaveToDisk);

	/** Resets only video/display/scalability settings to UE 5.9 project defaults. */
	void ResetVideoSettingsToDefaults();

	/** Resets only General, Sound, and mouse sensitivity settings to defaults. */
	void ResetPlayerSettingsToDefaults();

	/** Broadcasts OnPlayerSettingsChanged and saves GameUserSettings.ini (unless running with -SettingsDir overlay). */
	void ApplyPlayerSettings(bool bSaveToDisk = true);

	/**
	 * Imports settings from legacy Video.cfg (or -SettingsDir overlay for benchmarks/Gauntlet).
	 * When bForceOverlay is true, values override in-memory settings without writing GameUserSettings.ini.
	 */
	bool ImportLegacyVideoSettings(UStalkerMPGameInstance& Settings, bool bForceOverlay);

	/**
	 * Imports General.cfg, Sound.cfg, and sensitivity keys from Controls.cfg into GameUserSettings.ini once.
	 * When bForceOverlay is true, values override in-memory settings without writing GameUserSettings.ini.
	 */
	bool ImportLegacyPlayerSettings(UStalkerMPGameInstance& Settings, bool bForceOverlay);

	/** Updates the menu/lobby FPS cap context and reapplies t.MaxFPS immediately. */
	void SetMenuOrLobbyFPSCapActive(bool bInMenuOrLobby);
	bool IsMenuOrLobbyFPSCapActive() const { return bMenuOrLobbyFPSCap; }

	// Project-specific video settings
	int32 GetAntiAliasingMethod() const { return AntiAliasingMethod; }
	void SetAntiAliasingMethod(int32 InMethod);

	int32 GetFieldOfView() const { return FieldOfView; }
	void SetFieldOfView(int32 InFOV);

	float GetBrightness() const { return Brightness; }
	void SetBrightness(float InBrightness);

	/** 0 = Off, 1 = Medium (No Cloud Shadows), 2 = High (With Cloud Shadows) */
	int32 GetVolumetricCloudsQuality() const { return VolumetricCloudsQuality; }
	void SetVolumetricCloudsQuality(int32 InQuality);

	bool GetAmbientOcclusionEnabled() const { return bAmbientOcclusion; }
	void SetAmbientOcclusionEnabled(bool bEnabled);

	bool GetBloomEnabled() const { return bBloom; }
	void SetBloomEnabled(bool bEnabled);

	bool GetParallaxEnabled() const { return bParallax; }
	void SetParallaxEnabled(bool bEnabled);

	bool GetShowFPSEnabled() const { return bShowFPS; }
	void SetShowFPSEnabled(bool bEnabled);

	/** Convenience integer percentage [50..100] backed by UGameUserSettings::ResolutionScaleNormalized. */
	int32 GetScreenPercentageInt() const;
	void SetScreenPercentageInt(int32 Percentage);

	/** Convenience integer FPS limit (0 = Unlimited) backed by UGameUserSettings::FrameRateLimit. */
	int32 GetFPSLimitInt() const;
	void SetFPSLimitInt(int32 Limit);

	/** Normalizes AntiAliasingMethod to valid UE 5.9 values: 0 (Off), 1 (FXAA), 2 (TAA), 4 (TSR). */
	static int32 NormalizeAntiAliasingMethod(int32 Value, bool bFromLegacyVideoCfg = false);

	// General HUD & Interface settings
	float GetCrosshairLinesGap() const { return CrosshairLinesGap; }
	void SetCrosshairLinesGap(float InGap);

	float GetCrosshairLinesLength() const { return CrosshairLinesLength; }
	void SetCrosshairLinesLength(float InLength);

	float GetCrosshairLinesThickness() const { return CrosshairLinesThickness; }
	void SetCrosshairLinesThickness(float InThickness);

	float GetCrosshairInaccuracyScale() const { return CrosshairInaccuracyScale; }
	void SetCrosshairInaccuracyScale(float InScale);

	int32 GetMinimapSize() const { return MinimapSize; }
	void SetMinimapSize(int32 InSize);

	float GetMinimapZoom() const { return MinimapZoom; }
	void SetMinimapZoom(float InZoom);

	float GetMinimapIconsScale() const { return MinimapIconsScale; }
	void SetMinimapIconsScale(float InScale);

	float GetMapIconsScale() const { return MapIconsScale; }
	void SetMapIconsScale(float InScale);

	bool GetHideUI() const { return bHideUI; }
	void SetHideUI(bool bInHideUI);

	// Sound settings
	float GetMasterVolume() const { return MasterVolume; }
	void SetMasterVolume(float InVolume);

	float GetGameVolume() const { return GameVolume; }
	void SetGameVolume(float InVolume);

	float GetMusicVolume() const { return MusicVolume; }
	void SetMusicVolume(float InVolume);

	// Mouse sensitivity settings (negative values invert the axis)
	float GetHorizontalSensitivity() const { return HorizontalSensitivity; }
	void SetHorizontalSensitivity(float InSensitivity);

	float GetVerticalSensitivity() const { return VerticalSensitivity; }
	void SetVerticalSensitivity(float InSensitivity);

	/** Returns true when running with -SettingsDir overlay (benchmarks / Gauntlet). */
	bool IsUsingSettingsOverlay() const { return bUsingSettingsOverlay; }

	bool HasMigratedLegacyControlsCfg() const { return bMigratedLegacyControlsCfg; }
	void MarkLegacyControlsCfgMigrated(bool bSaveToDisk = true)
	{
		if (!bMigratedLegacyControlsCfg)
		{
			bMigratedLegacyControlsCfg = true;
			if (bSaveToDisk && !bUsingSettingsOverlay)
			{
				SaveSettings();
			}
		}
	}

	FOnStalkerVideoSettingsApplied OnVideoSettingsApplied;
	FOnStalkerPlayerSettingsChanged OnPlayerSettingsChanged;

protected:
	void ApplyProjectCVars();
	void ApplyEffectiveFrameRateLimit();

	/** 0 = Off, 1 = FXAA, 2 = TAA, 4 = TSR */
	UPROPERTY(Config)
	int32 AntiAliasingMethod = 4;

	UPROPERTY(Config)
	int32 FieldOfView = 90;

	UPROPERTY(Config)
	float Brightness = 2.2f;

	/** 0 = Off, 1 = Medium (no cloud shadows), 2 = High (with cloud shadows) */
	UPROPERTY(Config)
	int32 VolumetricCloudsQuality = 1;

	UPROPERTY(Config)
	bool bAmbientOcclusion = true;

	UPROPERTY(Config)
	bool bBloom = true;

	UPROPERTY(Config)
	bool bParallax = false;

	UPROPERTY(Config)
	bool bShowFPS = false;

	UPROPERTY(Config)
	bool bMigratedFromLegacyVideoCfg = false;

	// General settings
	UPROPERTY(Config)
	float CrosshairLinesGap = 0.0f;

	UPROPERTY(Config)
	float CrosshairLinesLength = 10.0f;

	UPROPERTY(Config)
	float CrosshairLinesThickness = 2.0f;

	UPROPERTY(Config)
	float CrosshairInaccuracyScale = 1.0f;

	UPROPERTY(Config)
	int32 MinimapSize = 250;

	UPROPERTY(Config)
	float MinimapZoom = 8.0f;

	UPROPERTY(Config)
	float MinimapIconsScale = 1.0f;

	UPROPERTY(Config)
	float MapIconsScale = 1.0f;

	UPROPERTY(Config)
	bool bHideUI = false;

	// Sound settings
	UPROPERTY(Config)
	float MasterVolume = 1.0f;

	UPROPERTY(Config)
	float GameVolume = 1.0f;

	UPROPERTY(Config)
	float MusicVolume = 1.0f;

	// Mouse sensitivity settings
	UPROPERTY(Config)
	float HorizontalSensitivity = 1.0f;

	UPROPERTY(Config)
	float VerticalSensitivity = 1.0f;

	UPROPERTY(Config)
	bool bMigratedLegacyPlayerSettings = false;

	UPROPERTY(Config)
	bool bMigratedLegacyControlsCfg = false;

private:
	bool bMenuOrLobbyFPSCap = false;
	bool bUsingSettingsOverlay = false;
};
