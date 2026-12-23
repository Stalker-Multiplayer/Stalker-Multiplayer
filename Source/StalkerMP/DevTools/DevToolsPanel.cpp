#include "DevToolsPanel.h"

#include "DevToolsComponent.h"
#include "StalkerMP/Levels/WeatherActor.h"
#include "StalkerMP/SMPFunctions.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "EngineUtils.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"

namespace
{
	const FLinearColor PanelBackground(0.025f, 0.032f, 0.035f, 0.93f);
	const FLinearColor SectionBackground(0.055f, 0.067f, 0.067f, 0.92f);
	const FLinearColor Accent(0.72f, 0.53f, 0.20f, 1.f);

	FSlateColor TextColor(const FLinearColor& Color)
	{
		return FSlateColor(Color);
	}

	FString DisplayWeather(const FString& Type)
	{
		if (Type == TEXT("clear")) return TEXT("Clear");
		if (Type == TEXT("partly")) return TEXT("Partly Cloudy");
		if (Type == TEXT("cloudy")) return TEXT("Cloudy");
		if (Type == TEXT("light_fog")) return TEXT("Light Fog");
		if (Type == TEXT("heavy_fog")) return TEXT("Heavy Fog");
		if (Type == TEXT("drizzle")) return TEXT("Cloudy + Drizzle");
		if (Type == TEXT("rainy")) return TEXT("Cloudy + Rain");
		if (Type == TEXT("thunder")) return TEXT("Storm (Rain + Thunder)");
		if (Type.StartsWith(TEXT("blowout"))) return TEXT("Blowout");

		FString Display = Type;
		Display.ReplaceInline(TEXT("_"), TEXT(" "));
		if (!Display.IsEmpty())
		{
			Display[0] = FChar::ToUpper(Display[0]);
		}
		return Display;
	}

	int32 WeatherSortOrder(const FString& Type)
	{
		static const TArray<FString> Order = {
			TEXT("clear"), TEXT("partly"), TEXT("cloudy"),
			TEXT("light_fog"), TEXT("heavy_fog"),
			TEXT("drizzle"), TEXT("rainy"), TEXT("thunder")
		};
		const int32 Index = Order.IndexOfByKey(Type);
		return Index != INDEX_NONE ? Index : 100;
	}

	void SortWeathersLogically(TArray<FString>& Types)
	{
		Types.Sort([](const FString& A, const FString& B)
		{
			const int32 OrderA = WeatherSortOrder(A);
			const int32 OrderB = WeatherSortOrder(B);
			return OrderA != OrderB ? OrderA < OrderB : A < B;
		});
	}
}

void SDevToolsPanel::Construct(const FArguments& InArgs)
{
	Tools = InArgs._Tools;

	TSharedRef<SVerticalBox> Sections = SNew(SVerticalBox);

	TSharedRef<SVerticalBox> TimeBody = SNew(SVerticalBox);
	TimeBody->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
	[
		SNew(STextBlock).Text(FText::FromString(TEXT("Presets"))).ColorAndOpacity(TextColor(Accent))
	];
	TSharedRef<SUniformGridPanel> Presets = SNew(SUniformGridPanel).SlotPadding(FMargin(2.f));
	struct FPreset { const TCHAR* Label; int32 Hour; int32 Minute; };
	const FPreset PresetsData[] = {
		{TEXT("05:30 Dawn"), 5, 30}, {TEXT("09:00 Morning"), 9, 0}, {TEXT("12:00 Noon"), 12, 0},
		{TEXT("17:30 Sunset"), 17, 30}, {TEXT("20:30 Dusk"), 20, 30}, {TEXT("00:00 Midnight"), 0, 0}
	};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(PresetsData); ++Index)
	{
		const FPreset& Preset = PresetsData[Index];
		Presets->AddSlot(Index % 3, Index / 3)[MakeButton(FText::FromString(Preset.Label), [this, H = Preset.Hour, M = Preset.Minute]() { SetPreset(H, M); })];
	}
	TimeBody->AddSlot().AutoHeight()[Presets];

	TSharedRef<SHorizontalBox> Steps = SNew(SHorizontalBox);
	struct FStep { const TCHAR* Label; int32 Seconds; };
	const FStep StepsData[] = {{TEXT("+15m"), 15 * 60}, {TEXT("+1h"), 60 * 60}, {TEXT("+3h"), 3 * 60 * 60}, {TEXT("+6h"), 6 * 60 * 60}};
	for (const FStep& Step : StepsData)
	{
		Steps->AddSlot().FillWidth(1.f).Padding(2.f)[MakeButton(FText::FromString(Step.Label), [this, Seconds = Step.Seconds]() { AddRelativeTime(Seconds); })];
	}
	TimeBody->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 4.f)[Steps];

	HourText = SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(FString::Printf(TEXT("Hour  %02d"), SelectedHour)); });
	MinuteText = SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(FString::Printf(TEXT("Minute  %02d"), SelectedMinute)); });
	HourSlider = SNew(SSlider).Value_Lambda([this]() { return SelectedHour / 23.f; }).OnValueChanged_Lambda([this](float Value) { SelectedHour = FMath::RoundToInt(Value * 23.f); });
	MinuteSlider = SNew(SSlider).Value_Lambda([this]() { return SelectedMinute / 59.f; }).OnValueChanged_Lambda([this](float Value) { SelectedMinute = FMath::RoundToInt(Value * 59.f); });
	TimeBody->AddSlot().AutoHeight().Padding(0.f, 4.f)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[HourText.ToSharedRef()] + SHorizontalBox::Slot().FillWidth(1.f).Padding(8.f, 0.f)[HourSlider.ToSharedRef()]];
	TimeBody->AddSlot().AutoHeight().Padding(0.f, 4.f)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[MinuteText.ToSharedRef()] + SHorizontalBox::Slot().FillWidth(1.f).Padding(8.f, 0.f)[MinuteSlider.ToSharedRef()]];

	TransitionSpinBox = SNew(SSpinBox<int32>).MinValue(0).MaxValue(60).Value_Lambda([this]() { return TransitionSeconds; }).OnValueChanged_Lambda([this](int32 Value) { TransitionSeconds = Value; });
	TimeBody->AddSlot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(TEXT("Transition (seconds)")))]
		+ SHorizontalBox::Slot().AutoWidth().Padding(10.f, 0.f)[TransitionSpinBox.ToSharedRef()]
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(8.f, 0.f)[MakeButton(FText::FromString(TEXT("Apply Time")), [this]() { ApplyTime(); })]
	];
	AddSection(Sections, FText::FromString(TEXT("Time of Day")), TimeBody);

	TSharedRef<SVerticalBox> WeatherBody = SNew(SVerticalBox);
	WeatherBody->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
	[
		SNew(STextBlock).Text(FText::FromString(TEXT("Active Weather (mutually exclusive)"))).ColorAndOpacity(TextColor(Accent))
	];

	TSharedRef<TArray<TSharedPtr<FString>>> WeatherOptions = MakeShared<TArray<TSharedPtr<FString>>>();
	TSharedPtr<FString> InitialSelection;
	if (Tools)
	{
		for (TActorIterator<AWeatherActor> It(Tools->GetWorld()); It; ++It)
		{
			TArray<FString> NormalTypes = It->GetNormalWeatherTypes();
			SortWeathersLogically(NormalTypes);
			const FString ActiveType = It->GetCurrentWeatherType();
			for (const FString& Type : NormalTypes)
			{
				TSharedPtr<FString> Option = MakeShared<FString>(Type);
				WeatherOptions->Add(Option);
				if (Type == ActiveType)
				{
					InitialSelection = Option;
				}
			}
			break;
		}
	}
	if (!InitialSelection.IsValid() && WeatherOptions->Num() > 0)
	{
		InitialSelection = (*WeatherOptions)[0];
	}

	TSharedRef<TSharedPtr<FString>> SelectedOption = MakeShared<TSharedPtr<FString>>(InitialSelection);
	WeatherBody->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
	[
		SNew(SComboBox<TSharedPtr<FString>>)
		.OptionsSource(&WeatherOptions.Get())
		.InitiallySelectedItem(InitialSelection)
		.OnGenerateWidget_Lambda([](TSharedPtr<FString> Item)
		{
			return SNew(STextBlock).Text(FText::FromString(Item.IsValid() ? DisplayWeather(*Item) : TEXT("None")));
		})
		.OnSelectionChanged_Lambda([this, SelectedOption, WeatherOptions](TSharedPtr<FString> NewSelection, ESelectInfo::Type SelectInfo)
		{
			if (NewSelection.IsValid())
			{
				*SelectedOption = NewSelection;
				if (SelectInfo != ESelectInfo::Direct)
				{
					ApplyWeather(*NewSelection, false);
				}
			}
		})
		[
			SNew(STextBlock).Text_Lambda([SelectedOption]()
			{
				return FText::FromString(SelectedOption->IsValid() ? DisplayWeather(**SelectedOption) : TEXT("Select Weather"));
			})
		]
	];

	WeatherBody->AddSlot().AutoHeight().Padding(0.f, 6.f, 0.f, 4.f)
	[
		SNew(STextBlock).Text(FText::FromString(TEXT("Blowout (overlay over current time of day)"))).ColorAndOpacity(TextColor(Accent))
	];
	WeatherBody->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(2.f)[MakeButton(FText::FromString(TEXT("Trigger Blowout")), [this]() { if (Tools) { Tools->Server_TriggerBlowout(); } })]
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(2.f)[MakeButton(FText::FromString(TEXT("Advance Phase")), [this]() { if (Tools) { Tools->Server_AdvanceBlowoutPhase(); } })]
	];
	WeatherBody->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[MakeWeatherChecklist()];
	AddSection(Sections, FText::FromString(TEXT("Weather")), WeatherBody);

	TSharedRef<SVerticalBox> PlayerBody = SNew(SVerticalBox);
	PlayerBody->AddSlot().AutoHeight().Padding(0.f, 2.f)[MakeButton(FText::FromString(TEXT("Respawn as Player")), [this]() { Respawn(false); })];
	PlayerBody->AddSlot().AutoHeight().Padding(0.f, 2.f)[MakeButton(FText::FromString(TEXT("Respawn as Spectator")), [this]() { Respawn(true); })];
	AddSection(Sections, FText::FromString(TEXT("Player & World")), PlayerBody);
	StatusText = SNew(STextBlock).AutoWrapText(true).ColorAndOpacity(FSlateColor(FLinearColor::White));

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(455.f)
				[
					SNew(SBorder).Padding(FMargin(14.f, 10.f)).BorderBackgroundColor(PanelBackground)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("DEVTOOLS"))).Font(FCoreStyle::GetDefaultFontStyle("Bold", 18)).ColorAndOpacity(TextColor(Accent))]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 8.f)[SNew(STextBlock).Text(FText::FromString(TEXT("P or Esc closes this panel"))).ColorAndOpacity(FSlateColor(FLinearColor(0.65f, 0.67f, 0.65f, 1.f)))]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[SNew(SBorder).Padding(8.f).BorderBackgroundColor(SectionBackground)[StatusText.ToSharedRef()]]
						+ SVerticalBox::Slot().FillHeight(1.f)[SNew(SScrollBox) + SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 14.f)[Sections]]
					]
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(SSpacer)]
		]
	];
	RefreshStatus();
}

void SDevToolsPanel::AddSection(const TSharedRef<SVerticalBox>& Sections, const FText& Title, const TSharedRef<SWidget>& Body, bool bInitiallyExpanded) const
{
	Sections->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
	[
		SNew(SExpandableArea).InitiallyCollapsed(!bInitiallyExpanded).BorderBackgroundColor(SectionBackground)
		.HeaderContent()[SNew(STextBlock).Text(Title).Font(FCoreStyle::GetDefaultFontStyle("Bold", 13)).ColorAndOpacity(TextColor(Accent))]
		.BodyContent()[SNew(SBorder).Padding(FMargin(8.f))[Body]]
	];
}

TSharedRef<SWidget> SDevToolsPanel::MakeButton(const FText& Label, TFunction<void()> Action) const
{
	return SNew(SButton).ButtonColorAndOpacity(FLinearColor(0.12f, 0.14f, 0.14f, 1.f)).OnClicked_Lambda([Action = MoveTemp(Action)]() { Action(); return FReply::Handled(); })[SNew(STextBlock).Text(Label).Justification(ETextJustify::Center)];
}

TSharedRef<SWidget> SDevToolsPanel::MakeWeatherButton(const FString& WeatherType, bool bSpecial)
{
	return MakeButton(FText::FromString(DisplayWeather(WeatherType)), [this, WeatherType, bSpecial]() { ApplyWeather(WeatherType, bSpecial); });
}

TSharedRef<SWidget> SDevToolsPanel::MakeWeatherChecklist()
{
	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox);
	TSharedRef<SVerticalBox> Checks = SNew(SVerticalBox);
	if (Tools)
	{
		for (TActorIterator<AWeatherActor> It(Tools->GetWorld()); It; ++It)
		{
			TArray<FString> Types = It->GetNormalWeatherTypes();
			SortWeathersLogically(Types);
			for (const FString& Type : Types)
			{
				TSharedRef<SCheckBox> Check = SNew(SCheckBox).IsChecked(ECheckBoxState::Checked)[SNew(STextBlock).Text(FText::FromString(DisplayWeather(Type)))];
				AllowedWeatherChecks.Add(Type, Check);
				Checks->AddSlot().AutoHeight().Padding(2.f)[Check];
			}
			break;
		}
	}
	Body->AddSlot().AutoHeight()[SNew(SExpandableArea).InitiallyCollapsed(true).HeaderContent()[SNew(STextBlock).Text(FText::FromString(TEXT("Allowed in Auto-Cycle"))).ColorAndOpacity(TextColor(Accent))].BodyContent()[SNew(SBorder).Padding(6.f)[Checks]]];
	Body->AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)[MakeButton(FText::FromString(TEXT("Apply Allowed")), [this]() { ApplyAllowedWeathers(); })];
	return Body;
}

void SDevToolsPanel::ApplyTime()
{
	if (Tools) { Tools->Server_ChangeTime(FTimecode(SelectedHour, SelectedMinute, 0, 0, false), TransitionSeconds, false); }
}

void SDevToolsPanel::SetPreset(int32 Hour, int32 Minute)
{
	SelectedHour = Hour;
	SelectedMinute = Minute;
	ApplyTime();
}

void SDevToolsPanel::AddRelativeTime(int32 Seconds)
{
	if (Tools) { Tools->Server_ChangeTime(USMPFunctions::SecondsToTimecode(Seconds), TransitionSeconds, true); }
}

void SDevToolsPanel::ApplyWeather(const FString& WeatherType, bool bSpecial)
{
	if (!Tools) { return; }
	int32 Now = 0;
	for (TActorIterator<AWeatherActor> It(Tools->GetWorld()); It; ++It) { Now = It->GetCurrentTime(); break; }
	const int32 Day = USMPFunctions::SECONDS_IN_DAY;
	const int32 Fade = 5;
	const FTimecode Start = USMPFunctions::SecondsToTimecode(Now % Day);
	const FTimecode FullStart = USMPFunctions::SecondsToTimecode((Now + Fade) % Day);
	const FTimecode FullEnd = USMPFunctions::SecondsToTimecode((Now + 2 * 60 * 60 - Fade) % Day);
	const FTimecode End = USMPFunctions::SecondsToTimecode((Now + 2 * 60 * 60) % Day);
	Tools->Server_OverrideWeather(WeatherType, Start, FullStart, FullEnd, End, bSpecial);
}

void SDevToolsPanel::ApplyAllowedWeathers()
{
	if (!Tools) { return; }
	TArray<FString> Allowed;
	for (const TPair<FString, TSharedPtr<SCheckBox>>& Pair : AllowedWeatherChecks)
	{
		if (Pair.Value.IsValid() && Pair.Value->IsChecked()) { Allowed.Add(Pair.Key); }
	}
	Tools->Server_SetAllowedWeathers(Allowed);
}

void SDevToolsPanel::Respawn(bool bSpectator)
{
	ABasePlayerController* PC = Tools ? Cast<ABasePlayerController>(Tools->GetOwner()) : nullptr;
	if (PC && PC->PlayerCameraManager) { Tools->Server_Respawn(PC->PlayerCameraManager->GetActorTransform(), bSpectator); }
}

void SDevToolsPanel::Close()
{
	if (Tools) { Tools->HideMenu(); }
}

void SDevToolsPanel::RefreshStatus()
{
	if (!StatusText.IsValid()) { return; }
	FString Time = TEXT("--:--:--");
	FString Current = TEXT("unknown");
	FString Next = TEXT("unknown");
	int32 Seconds = 0;
	float Blend = 0.f;
	if (Tools)
	{
		for (TActorIterator<AWeatherActor> It(Tools->GetWorld()); It; ++It)
		{
			Seconds = It->GetCurrentTime();
			Time = FString::Printf(TEXT("%02d:%02d:%02d"), (Seconds / 3600) % 24, (Seconds / 60) % 60, Seconds % 60);
			Current = It->GetCurrentWeatherType();
			Next = It->GetNextWeatherType();
			Blend = It->GetWeatherLerpValue() * 100.f;
			break;
		}
	}
	const FString Status = Tools ? Tools->GetWorldEventStatusText() : TEXT("Blowout: unavailable");
	StatusText->SetText(FText::FromString(FString::Printf(TEXT("Time  %s\nWeather  %s -> %s  (%d%%)\n%s"), *Time, *DisplayWeather(Current), *DisplayWeather(Next), FMath::RoundToInt(Blend), *Status)));
}

void SDevToolsPanel::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	RefreshStatus();
}

FReply SDevToolsPanel::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape || InKeyEvent.GetKey() == EKeys::P)
	{
		Close();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}
