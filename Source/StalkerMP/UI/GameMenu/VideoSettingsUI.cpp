// Fill out your copyright notice in the Description page of Project Settings.

#include "VideoSettingsUI.h"

#include "StalkerMP/Settings/VideoSettings.h"
#include "StalkerMP/StalkerMPGameInstance.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CheckBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Engine/World.h"
#include "Templates/UnrealTemplate.h"
#include "Kismet/KismetSystemLibrary.h"


// ------------------------------------------------------------------------- Screen Settings --------------------------------------------------------------------------

void UVideoSettingsUI::NativeConstruct()
{
	TGuardValue<bool> Initializing(bIsInitializing, true);
	Super::NativeConstruct();

	UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
	if (!Settings)
	{
		return;
	}

	OnFullscreenModeOptionsUpdated({ 0, 1, 2 });
	SetFullscreenMode(StalkerVideo::FullscreenMode.Read(*Settings));
	SetScreenResolution(StalkerVideo::ReadResolution(*Settings));

	SetScreenPercentage(StalkerVideo::ScreenPercentage.Read(*Settings));
	SetBrightness(StalkerVideo::ReadBrightness(*Settings));
	SetFieldOfView(StalkerVideo::FieldOfView.Read(*Settings));

	FillQualityOptions();
	SetAntialiasingMethod(StalkerVideo::AntialiasingMethod.Read(*Settings));
	SetAntialiasingQuality(StalkerVideo::AntialiasingQuality.Read(*Settings));
	SetEffectsQuality(StalkerVideo::EffectsQuality.Read(*Settings));
	SetPostProcessQuality(StalkerVideo::PostProcessQuality.Read(*Settings));
	SetShadowQuality(StalkerVideo::ShadowQuality.Read(*Settings));
	SetTextureQuality(StalkerVideo::TextureQuality.Read(*Settings));
	SetAmbientOcclusion(StalkerVideo::AmbientOcclusion.Read(*Settings) > 0);
	SetBloom(StalkerVideo::Bloom.Read(*Settings) > 0);
	SetParallax(StalkerVideo::Parallax.Read(*Settings) != 0);
	SetFoliageDensity(StalkerVideo::FoliageDensity.Read(*Settings));
	SetFoliageDistance(StalkerVideo::FoliageDistance.Read(*Settings));
	SetShowFPS(StalkerVideo::ShowFPS.Read(*Settings) > 0);
	InitializeFrameRateSettings(Settings);
}

void UVideoSettingsUI::InitializeFrameRateSettings(UStalkerMPGameInstance* Settings)
{
	if (!FPSLimitComboBox)
	{
		if (!ensure(VerticalBox_65))
		{
			return;
		}

		FPSLimitComboBox = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass());
		for (int Limit : StalkerVideo::FPSLimitOptions)
		{
			FPSLimitComboBox->AddOption(Limit == 0
				? NSLOCTEXT("VideoSettings", "Unlimited", "Unlimited").ToString()
				: FString::FromInt(Limit));
		}
		FPSLimitComboBox->SetToolTipText(NSLOCTEXT("VideoSettings", "FPSLimitHint", "The main menu and lobby are capped at 60 FPS."));
		UHorizontalBox* LimitRow = AddSettingsRow(VerticalBox_65, NSLOCTEXT("VideoSettings", "FPSLimit", "FPS Limit"), 0.7f);
		AddSettingsColumn(LimitRow, FPSLimitComboBox, 0.3f, FMargin(0.f, 16.f, 16.f, 16.f));

		VSyncCheckBox = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass());
		UHorizontalBox* VSyncRow = AddSettingsRow(VerticalBox_65, NSLOCTEXT("VideoSettings", "VSync", "VSync"), 0.7f);
		VSyncRow->AddChildToHorizontalBox(VSyncCheckBox)->SetVerticalAlignment(VAlign_Center);

		FPSLimitComboBox->OnSelectionChanged.AddDynamic(this, &UVideoSettingsUI::OnFPSLimitChanged);
		VSyncCheckBox->OnCheckStateChanged.AddDynamic(this, &UVideoSettingsUI::OnVSyncChanged);
	}

	const int Limit = StalkerVideo::NormalizeFPSLimit(StalkerVideo::FPSLimit.Read(*Settings));
	const bool bVSync = StalkerVideo::VSync.Read(*Settings) == 1;
	FPSLimitComboBox->SetSelectedIndex(StalkerVideo::FPSLimitOptions.IndexOfByKey(Limit));
	VSyncCheckBox->SetIsChecked(bVSync);
}

void UVideoSettingsUI::OnFPSLimitChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	const int Index = FPSLimitComboBox->FindOptionIndex(SelectedItem);
	if (!bIsInitializing && StalkerVideo::FPSLimitOptions.IsValidIndex(Index))
	{
		ApplyIntSetting(ESettingsType::Video, StalkerVideo::FPSLimit.Key, StalkerVideo::FPSLimitOptions[Index]);
	}
}

void UVideoSettingsUI::OnVSyncChanged(bool bChecked)
{
	if (!bIsInitializing)
	{
		ApplyIntSetting(ESettingsType::Video, StalkerVideo::VSync.Key, bChecked ? 1 : 0);
	}
}

void UVideoSettingsUI::SetFullscreenMode(int WindowMode)
{
	OnFullscreenModeValueUpdated(WindowMode);
	UpdateScreenResolutionOptions(WindowMode);

	CurrentWindowMode = WindowMode;
}

void UVideoSettingsUI::UpdateScreenResolutionOptions(int CurrentFullscreenMode)
{
	TArray<FIntPoint> ResolutionOptions;
	switch (CurrentFullscreenMode)
	{
	case 0: // fullscreen
		UKismetSystemLibrary::GetSupportedFullscreenResolutions(ResolutionOptions);
		break;
	case 1: // windowed_fullscreen
		break;
	case 2: // windowed
		UKismetSystemLibrary::GetConvenientWindowedResolutions(ResolutionOptions);
		break;
	}
	OnScreenResolutionOptionsUpdated(ResolutionOptions);
}

void UVideoSettingsUI::SetScreenResolution(FIntPoint Resolution)
{
	CurrentResolution = Resolution;
}

void UVideoSettingsUI::ApplyScreenSettings()
{
	if (bIsInitializing || CurrentResolution.X <= 0 || CurrentResolution.Y <= 0)
	{
		return;
	}
	StalkerVideo::ApplyDisplayMode(GetWorld(), CurrentWindowMode, CurrentResolution, true);

	if (UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>())
	{
		Settings->PutIntSettingValue(ESettingsType::Video, StalkerVideo::FullscreenMode.Key, CurrentWindowMode);
		Settings->PutStringSettingValue(ESettingsType::Video, StalkerVideo::ScreenResolutionKey,
			FString::FromInt(CurrentResolution.X) + TEXT("x") + FString::FromInt(CurrentResolution.Y));
		Settings->SaveSettings(ESettingsType::Video);
	}
}




// ------------------------------------------------------------------------- Advanced Settings --------------------------------------------------------------------------

void UVideoSettingsUI::SetScreenPercentage(int ScreenPercentage)
{
	ScreenPercentage = StalkerVideo::ScreenPercentage.Normalize(ScreenPercentage);
	OnScreenPercentageUpdated(ScreenPercentage);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::ScreenPercentage.Key, ScreenPercentage);
}

void UVideoSettingsUI::SetBrightness(float Brightness)
{
	Brightness = FMath::Clamp(Brightness, 0.5f, 5.0f);
	OnBrightnessUpdated(Brightness);

	ApplyFloatSetting(ESettingsType::Video, StalkerVideo::BrightnessKey, Brightness);
}

void UVideoSettingsUI::SetFieldOfView(int FieldOfView)
{
	FieldOfView = StalkerVideo::FieldOfView.Normalize(FieldOfView);
	OnFieldOfViewUpdated(FieldOfView);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::FieldOfView.Key, FieldOfView);
}

void UVideoSettingsUI::SetAntialiasingMethod(int AntialiasingMethod)
{
	AntialiasingMethod = StalkerVideo::AntialiasingMethod.Normalize(AntialiasingMethod);
	OnAntialiasingMethodUpdated(AntialiasingMethod);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::AntialiasingMethod.Key, AntialiasingMethod);
}

void UVideoSettingsUI::SetAntialiasingQuality(int AntialiasingQuality)
{
	AntialiasingQuality = StalkerVideo::AntialiasingQuality.Normalize(AntialiasingQuality);
	OnAntialiasingQualityUpdated(AntialiasingQuality);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::AntialiasingQuality.Key, AntialiasingQuality);
}

void UVideoSettingsUI::SetEffectsQuality(int EffectsQuality)
{
	EffectsQuality = StalkerVideo::EffectsQuality.Normalize(EffectsQuality);
	OnEffectsQualityUpdated(EffectsQuality);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::EffectsQuality.Key, EffectsQuality);
}

void UVideoSettingsUI::SetPostProcessQuality(int PostProcessQuality)
{
	PostProcessQuality = StalkerVideo::PostProcessQuality.Normalize(PostProcessQuality);
	OnPostProcessQualityUpdated(PostProcessQuality);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::PostProcessQuality.Key, PostProcessQuality);
}

void UVideoSettingsUI::SetShadowQuality(int ShadowQuality)
{
	ShadowQuality = StalkerVideo::ShadowQuality.Normalize(ShadowQuality);
	OnShadowQualityUpdated(ShadowQuality);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::ShadowQuality.Key, ShadowQuality);
}

void UVideoSettingsUI::SetTextureQuality(int TextureQuality)
{
	TextureQuality = StalkerVideo::TextureQuality.Normalize(TextureQuality);
	OnTextureQualityUpdated(TextureQuality);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::TextureQuality.Key, TextureQuality);
}

void UVideoSettingsUI::SetAmbientOcclusion(bool AmbientOcclusion)
{
	OnAmbientOcclusionUpdated(AmbientOcclusion);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::AmbientOcclusion.Key, AmbientOcclusion);
}

void UVideoSettingsUI::SetBloom(bool Bloom)
{
	OnBloomUpdated(Bloom);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::Bloom.Key, Bloom);
}

void UVideoSettingsUI::SetParallax(bool Parallax)
{
	OnParallaxUpdated(Parallax);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::Parallax.Key, Parallax);
}

void UVideoSettingsUI::SetFoliageDensity(int FoliageDensity)
{
	FoliageDensity = StalkerVideo::FoliageDensity.Normalize(FoliageDensity);
	OnFoliageDensityUpdated(FoliageDensity);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::FoliageDensity.Key, FoliageDensity);
}

void UVideoSettingsUI::SetFoliageDistance(int FoliageDistance)
{
	FoliageDistance = StalkerVideo::FoliageDistance.Normalize(FoliageDistance);
	OnFoliageDistanceUpdated(FoliageDistance);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::FoliageDistance.Key, FoliageDistance);
}

void UVideoSettingsUI::SetShowFPS(bool ShowFPS)
{
	OnShowFPSUpdated(ShowFPS);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::ShowFPS.Key, ShowFPS ? 1 : 0);
}
