#include "VideoSettingsUI.h"

#include "StalkerMP/Settings/StalkerGameUserSettings.h"
#include "StalkerMP/Settings/VideoSettings.h"

#include "Kismet/KismetSystemLibrary.h"

#define LOCTEXT_NAMESPACE "VideoSettings"

namespace
{
	TArray<FText> MakeScalabilityOptions()
	{
		return {
			LOCTEXT("QualityLow", "Low"),
			LOCTEXT("QualityMedium", "Medium"),
			LOCTEXT("QualityHigh", "High"),
			LOCTEXT("QualityEpic", "Epic"),
			LOCTEXT("QualityCinematic", "Cinematic")
		};
	}

	TArray<FText> MakeOverallPresetOptions()
	{
		return {
			LOCTEXT("QualityLow", "Low"),
			LOCTEXT("QualityMedium", "Medium"),
			LOCTEXT("QualityHigh", "High"),
			LOCTEXT("QualityEpic", "Epic"),
			LOCTEXT("QualityCinematic", "Cinematic"),
			LOCTEXT("QualityCustom", "Custom")
		};
	}

	const TArray<int32> AAMethodValues = { 0, 1, 2, 4 };
}

void UVideoSettingsUI::SyncFromSettings()
{
	if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
	{
		PendingWindowMode = static_cast<int32>(Settings->GetFullscreenMode());
		PendingResolution = Settings->GetScreenResolution();
		RebuildAvailableResolutions();
	}
	Super::SyncFromSettings();
}

void UVideoSettingsUI::RebuildAvailableResolutions()
{
	AvailableResolutions.Reset();
	if (PendingWindowMode == 0)
	{
		UKismetSystemLibrary::GetSupportedFullscreenResolutions(AvailableResolutions);
	}
	else if (PendingWindowMode == 2)
	{
		UKismetSystemLibrary::GetConvenientWindowedResolutions(AvailableResolutions);
	}
	else if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
	{
		AvailableResolutions.Add(Settings->GetDesktopResolution());
	}

	if (PendingResolution.X > 0 && PendingResolution.Y > 0 && !AvailableResolutions.Contains(PendingResolution))
	{
		AvailableResolutions.Add(PendingResolution);
	}
}

void UVideoSettingsUI::ApplyPendingDisplaySettings()
{
	UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
	if (!Settings || PendingResolution.X <= 0 || PendingResolution.Y <= 0)
	{
		return;
	}

	Settings->SetFullscreenMode(EWindowMode::ConvertIntToWindowMode(FMath::Clamp(PendingWindowMode, 0, 2)));
	Settings->SetScreenResolution(PendingResolution);
	Settings->ApplyAllSettings(GetWorld(), false, true);
	Settings->ConfirmVideoMode();
	RefreshAllItems();
}

void UVideoSettingsUI::ApplyNonResolutionChange(UStalkerGameUserSettings& Settings)
{
	Settings.ApplyNonResolutionSettings();
	if (!Settings.IsUsingSettingsOverlay())
	{
		Settings.SaveSettings();
	}
	RefreshAllItems();
}

void UVideoSettingsUI::BuildSettingItems()
{
	// --------------------------------------------------------- Display ---------------------------------------------------------
	AddHeader(LOCTEXT("HeaderDisplay", "Display"));

	AddDiscrete(
		LOCTEXT("FullscreenMode", "Display Mode"),
		LOCTEXT("FullscreenModeDesc", "Fullscreen, Borderless Windowed, or Windowed mode. Press Apply Display Settings to commit."),
		{
			LOCTEXT("ModeFullscreen", "Fullscreen"),
			LOCTEXT("ModeBorderless", "Windowed Fullscreen"),
			LOCTEXT("ModeWindowed", "Windowed")
		},
		[this]() { return FMath::Clamp(PendingWindowMode, 0, 2); },
		[this](int32 Index)
		{
			PendingWindowMode = FMath::Clamp(Index, 0, 2);
			RebuildAvailableResolutions();
			if (PendingWindowMode == 1 && AvailableResolutions.Num() > 0)
			{
				PendingResolution = AvailableResolutions[0];
			}
			if (ResolutionItem)
			{
				ResolutionItem->NotifyValueChanged();
			}
		});

	ResolutionItem = AddDiscrete(
		LOCTEXT("ScreenResolution", "Resolution"),
		LOCTEXT("ScreenResolutionDesc", "Output display resolution. Press Apply Display Settings to commit."),
		{},
		[this]()
		{
			const int32 Found = AvailableResolutions.IndexOfByKey(PendingResolution);
			return Found != INDEX_NONE ? Found : 0;
		},
		[this](int32 Index)
		{
			if (AvailableResolutions.IsValidIndex(Index))
			{
				PendingResolution = AvailableResolutions[Index];
			}
		},
		[this]() { return PendingWindowMode != 1; });

	ResolutionItem->OptionsProvider = [this](TArray<FText>& OutOptions)
	{
		for (const FIntPoint& Res : AvailableResolutions)
		{
			OutOptions.Add(FText::FromString(FString::Printf(TEXT("%dx%d"), Res.X, Res.Y)));
		}
	};

	AddAction(
		LOCTEXT("ApplyDisplay", "Apply Display Settings"),
		LOCTEXT("ApplyDisplayDesc", "Applies the selected display mode and screen resolution."),
		LOCTEXT("ApplyButton", "Apply"),
		[this]() { ApplyPendingDisplaySettings(); });

	AddToggle(
		LOCTEXT("VSync", "VSync"),
		LOCTEXT("VSyncDesc", "Synchronizes frame presentation with monitor refresh rate to prevent screen tearing."),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? Settings->IsVSyncEnabled() : false;
		},
		[this](bool bEnabled)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetVSyncEnabled(bEnabled);
				ApplyNonResolutionChange(*Settings);
			}
		});

	TArray<FText> FPSLabels;
	for (int32 Limit : StalkerVideo::FPSLimitOptions)
	{
		FPSLabels.Add(Limit == 0 ? LOCTEXT("FPSUnlimited", "Unlimited") : FText::AsNumber(Limit));
	}
	AddDiscrete(
		LOCTEXT("FPSLimit", "FPS Limit"),
		LOCTEXT("FPSLimitDesc", "Maximum frame rate during gameplay. Main menu and lobby are capped at 60 FPS."),
		MoveTemp(FPSLabels),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			const int32 Limit = Settings ? Settings->GetFPSLimitInt() : 0;
			const int32 Index = StalkerVideo::FPSLimitOptions.IndexOfByKey(Limit);
			return Index != INDEX_NONE ? Index : StalkerVideo::FPSLimitOptions.Num() - 1;
		},
		[this](int32 Index)
		{
			if (StalkerVideo::FPSLimitOptions.IsValidIndex(Index))
			{
				if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
				{
					Settings->SetFPSLimitInt(StalkerVideo::FPSLimitOptions[Index]);
					ApplyNonResolutionChange(*Settings);
				}
			}
		});

	AddScalar(
		LOCTEXT("FieldOfView", "Field of View"),
		LOCTEXT("FieldOfViewDesc", "Horizontal camera field of view in degrees."),
		60.0f, 120.0f, 1.0f, true, LOCTEXT("UnitDeg", "°"),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return static_cast<float>(Settings ? Settings->GetFieldOfView() : 90);
		},
		[this](float Value)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetFieldOfView(FMath::RoundToInt(Value));
				ApplyNonResolutionChange(*Settings);
			}
		});

	AddScalar(
		LOCTEXT("Brightness", "Brightness (Gamma)"),
		LOCTEXT("BrightnessDesc", "Adjusts display gamma curve (default 2.2)."),
		1.5f, 3.0f, 0.05f, false, FText::GetEmpty(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? Settings->GetBrightness() : 2.2f;
		},
		[this](float Value)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetBrightness(Value);
				ApplyNonResolutionChange(*Settings);
			}
		});

	// --------------------------------------------------------- Anti-Aliasing & Scaling ---------------------------------------------------------
	AddHeader(LOCTEXT("HeaderAA", "Anti-Aliasing & Resolution Scaling"));

	AddDiscrete(
		LOCTEXT("AntiAliasingMethod", "Anti-Aliasing Method"),
		LOCTEXT("AntiAliasingMethodDesc", "TSR (Temporal Super Resolution) is recommended for UE 5.9 and Lumen."),
		{
			LOCTEXT("AAOff", "Off"),
			LOCTEXT("AAFXAA", "FXAA"),
			LOCTEXT("AATAA", "TAA"),
			LOCTEXT("AATSR", "TSR")
		},
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			const int32 Method = Settings ? Settings->GetAntiAliasingMethod() : 4;
			const int32 Index = AAMethodValues.IndexOfByKey(Method);
			return Index != INDEX_NONE ? Index : 3;
		},
		[this](int32 Index)
		{
			if (AAMethodValues.IsValidIndex(Index))
			{
				if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
				{
					Settings->SetAntiAliasingMethod(AAMethodValues[Index]);
					ApplyNonResolutionChange(*Settings);
				}
			}
		});

	AddDiscrete(
		LOCTEXT("AntiAliasingQuality", "Anti-Aliasing Quality"),
		LOCTEXT("AntiAliasingQualityDesc", "Controls TSR/TAA/FXAA quality level (sg.AntiAliasingQuality)."),
		MakeScalabilityOptions(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? FMath::Clamp(Settings->GetAntiAliasingQuality(), 0, 4) : 2;
		},
		[this](int32 Index)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetAntiAliasingQuality(Index);
				ApplyNonResolutionChange(*Settings);
			}
		},
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return !Settings || Settings->GetAntiAliasingMethod() != 0;
		});

	AddScalar(
		LOCTEXT("ScreenPercentage", "Resolution Scale"),
		LOCTEXT("ScreenPercentageDesc", "Internal 3D rendering resolution percentage (r.ScreenPercentage). Works best with TSR."),
		50.0f, 100.0f, 5.0f, true, LOCTEXT("UnitPercent", "%"),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return static_cast<float>(Settings ? Settings->GetScreenPercentageInt() : 100);
		},
		[this](float Value)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetScreenPercentageInt(FMath::RoundToInt(Value));
				ApplyNonResolutionChange(*Settings);
			}
		});

	// --------------------------------------------------------- Graphics Quality ---------------------------------------------------------
	AddHeader(LOCTEXT("HeaderQuality", "Graphics Quality"));

	OverallPresetItem = AddDiscrete(
		LOCTEXT("OverallQuality", "Overall Quality Preset"),
		LOCTEXT("OverallQualityDesc", "Sets all scalability groups together. Switches to Custom when individual groups differ."),
		MakeOverallPresetOptions(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			const int32 Level = Settings ? Settings->GetOverallScalabilityLevel() : 2;
			return (Level >= 0 && Level <= 4) ? Level : 5;
		},
		[this](int32 Index)
		{
			if (Index >= 0 && Index <= 4)
			{
				if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
				{
					Settings->SetOverallScalabilityLevel(Index);
					ApplyNonResolutionChange(*Settings);
				}
			}
		});

	AddAction(
		LOCTEXT("AutoDetect", "Auto-Detect Hardware"),
		LOCTEXT("AutoDetectDesc", "Runs the UE5 hardware benchmark to select recommended scalability levels for your GPU and CPU."),
		LOCTEXT("AutoDetectButton", "Auto-Detect"),
		[this]()
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->RunHardwareBenchmark();
				Settings->ApplyHardwareBenchmarkResults();
				ApplyNonResolutionChange(*Settings);
			}
		});

	AddDiscrete(
		LOCTEXT("ViewDistance", "View Distance"),
		LOCTEXT("ViewDistanceDesc", "Controls draw distance and LOD bias for world geometry and foliage (sg.ViewDistanceQuality)."),
		MakeScalabilityOptions(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? FMath::Clamp(Settings->GetViewDistanceQuality(), 0, 4) : 2;
		},
		[this](int32 Index)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetViewDistanceQuality(Index);
				ApplyNonResolutionChange(*Settings);
			}
		});

	AddDiscrete(
		LOCTEXT("GlobalIllumination", "Global Illumination (Lumen GI)"),
		LOCTEXT("GlobalIlluminationDesc", "Controls dynamic indirect lighting. High and above enable Lumen GI; Medium and Low disable Lumen GI for higher FPS."),
		MakeScalabilityOptions(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? FMath::Clamp(Settings->GetGlobalIlluminationQuality(), 0, 4) : 2;
		},
		[this](int32 Index)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetGlobalIlluminationQuality(Index);
				ApplyNonResolutionChange(*Settings);
			}
		});

	AddDiscrete(
		LOCTEXT("Reflections", "Reflections (Lumen)"),
		LOCTEXT("ReflectionsDesc", "Controls Lumen and screen-space reflection quality (sg.ReflectionQuality)."),
		MakeScalabilityOptions(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? FMath::Clamp(Settings->GetReflectionQuality(), 0, 4) : 2;
		},
		[this](int32 Index)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetReflectionQuality(Index);
				ApplyNonResolutionChange(*Settings);
			}
		});

	AddDiscrete(
		LOCTEXT("Shadows", "Shadow Quality"),
		LOCTEXT("ShadowsDesc", "Controls shadow map resolution, cascades, and filtering (sg.ShadowQuality)."),
		MakeScalabilityOptions(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? FMath::Clamp(Settings->GetShadowQuality(), 0, 4) : 2;
		},
		[this](int32 Index)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetShadowQuality(Index);
				ApplyNonResolutionChange(*Settings);
			}
		});

	AddDiscrete(
		LOCTEXT("Textures", "Texture Quality"),
		LOCTEXT("TexturesDesc", "Controls texture streaming pool size and anisotropic filtering (sg.TextureQuality)."),
		MakeScalabilityOptions(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? FMath::Clamp(Settings->GetTextureQuality(), 0, 4) : 2;
		},
		[this](int32 Index)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetTextureQuality(Index);
				ApplyNonResolutionChange(*Settings);
			}
		});

	AddDiscrete(
		LOCTEXT("Effects", "Effects Quality"),
		LOCTEXT("EffectsDesc", "Controls particle systems, volumetric fog, and translucency quality (sg.EffectsQuality)."),
		MakeScalabilityOptions(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? FMath::Clamp(Settings->GetVisualEffectQuality(), 0, 4) : 2;
		},
		[this](int32 Index)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetVisualEffectQuality(Index);
				ApplyNonResolutionChange(*Settings);
			}
		});

	AddDiscrete(
		LOCTEXT("VolumetricClouds", "Volumetric Clouds"),
		LOCTEXT("VolumetricCloudsDesc", "Off disables volumetric clouds; Medium renders clouds without ground shadows; High enables cloud shadows."),
		{
			LOCTEXT("CloudsOff", "Off"),
			LOCTEXT("CloudsMedium", "Medium (No Shadows)"),
			LOCTEXT("CloudsHigh", "High (With Shadows)")
		},
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? FMath::Clamp(Settings->GetVolumetricCloudsQuality(), 0, 2) : 1;
		},
		[this](int32 Index)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetVolumetricCloudsQuality(Index);
				ApplyNonResolutionChange(*Settings);
			}
		});

	AddDiscrete(
		LOCTEXT("PostProcess", "Post-Processing Quality"),
		LOCTEXT("PostProcessDesc", "Controls bloom, ambient occlusion, and tonemapping quality (sg.PostProcessQuality)."),
		MakeScalabilityOptions(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? FMath::Clamp(Settings->GetPostProcessingQuality(), 0, 4) : 2;
		},
		[this](int32 Index)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetPostProcessingQuality(Index);
				ApplyNonResolutionChange(*Settings);
			}
		});

	AddDiscrete(
		LOCTEXT("Foliage", "Foliage Quality"),
		LOCTEXT("FoliageDesc", "Controls grass and vegetation density (sg.FoliageQuality)."),
		MakeScalabilityOptions(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? FMath::Clamp(Settings->GetFoliageQuality(), 0, 4) : 2;
		},
		[this](int32 Index)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetFoliageQuality(Index);
				ApplyNonResolutionChange(*Settings);
			}
		});

	AddDiscrete(
		LOCTEXT("Shading", "Shading Quality"),
		LOCTEXT("ShadingDesc", "Controls material and lighting shader complexity (sg.ShadingQuality)."),
		MakeScalabilityOptions(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? FMath::Clamp(Settings->GetShadingQuality(), 0, 4) : 2;
		},
		[this](int32 Index)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetShadingQuality(Index);
				ApplyNonResolutionChange(*Settings);
			}
		});

	// --------------------------------------------------------- Advanced ---------------------------------------------------------
	AddHeader(LOCTEXT("HeaderAdvanced", "Advanced"));

	AddToggle(
		LOCTEXT("AmbientOcclusion", "Screen Space Ambient Occlusion"),
		LOCTEXT("AmbientOcclusionDesc", "Enables SSAO contact darkening when Lumen GI is disabled."),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? Settings->GetAmbientOcclusionEnabled() : true;
		},
		[this](bool bEnabled)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetAmbientOcclusionEnabled(bEnabled);
				ApplyNonResolutionChange(*Settings);
			}
		});

	AddToggle(
		LOCTEXT("Bloom", "Bloom"),
		LOCTEXT("BloomDesc", "Enables light glow around bright sources and anomalies."),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? Settings->GetBloomEnabled() : true;
		},
		[this](bool bEnabled)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetBloomEnabled(bEnabled);
				ApplyNonResolutionChange(*Settings);
			}
		});

	AddToggle(
		LOCTEXT("Parallax", "Parallax Occlusion Mapping"),
		LOCTEXT("ParallaxDesc", "Enables surface depth relief on supported world materials."),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? Settings->GetParallaxEnabled() : false;
		},
		[this](bool bEnabled)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetParallaxEnabled(bEnabled);
				ApplyNonResolutionChange(*Settings);
			}
		});

	AddToggle(
		LOCTEXT("ShowFPS", "Show FPS Counter"),
		LOCTEXT("ShowFPSDesc", "Displays the engine frame rate counter overlay."),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? Settings->GetShowFPSEnabled() : false;
		},
		[this](bool bEnabled)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetShowFPSEnabled(bEnabled);
				ApplyNonResolutionChange(*Settings);
			}
		});

	AddAction(
		LOCTEXT("ResetDefaults", "Reset Video Settings"),
		LOCTEXT("ResetDefaultsDesc", "Restores all graphics and display settings to their UE 5.9 project defaults."),
		LOCTEXT("ResetButton", "Reset to Defaults"),
		[this]()
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->ResetVideoSettingsToDefaults();
				ApplyNonResolutionChange(*Settings);
			}
		});
}

#undef LOCTEXT_NAMESPACE
