#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "StalkerGameUserSettings.generated.h"

class UStalkerMPGameInstance;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnStalkerVideoSettingsApplied, const UStalkerGameUserSettings&);

/**
 * Native UE 5.9 UGameUserSettings subclass for Stalker Multiplayer.
 * Owns all display, scalability, Lumen GI/Reflections, Volumetric Clouds, TSR, and HUD video settings.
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

	/**
	 * Imports settings from legacy Video.cfg (or -SettingsDir overlay for benchmarks/Gauntlet).
	 * When bForceOverlay is true, values override in-memory settings without writing GameUserSettings.ini.
	 */
	bool ImportLegacyVideoSettings(UStalkerMPGameInstance& Settings, bool bForceOverlay);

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

	/** Returns true when running with -SettingsDir overlay (benchmarks / Gauntlet). */
	bool IsUsingSettingsOverlay() const { return bUsingSettingsOverlay; }

	FOnStalkerVideoSettingsApplied OnVideoSettingsApplied;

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

private:
	bool bMenuOrLobbyFPSCap = false;
	bool bUsingSettingsOverlay = false;
};
