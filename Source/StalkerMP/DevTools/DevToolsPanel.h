#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SCheckBox;
class SSlider;
template<typename NumericType> class SSpinBox;
class STextBlock;
class SVerticalBox;
class UDevToolsComponent;

/** Runtime Slate debug panel. It deliberately talks to DevToolsComponent only through its RPC API. */
class SDevToolsPanel final : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDevToolsPanel) {}
		SLATE_ARGUMENT(UDevToolsComponent*, Tools)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

	void AddSection(const TSharedRef<SVerticalBox>& Sections, const FText& Title,
		const TSharedRef<SWidget>& Body, bool bInitiallyExpanded = true) const;
	TSharedRef<SWidget> MakeButton(const FText& Label, TFunction<void()> Action) const;
	TSharedRef<SWidget> MakeWeatherButton(const FString& WeatherType, bool bSpecial);
	TSharedRef<SWidget> MakeWeatherChecklist();

	void ApplyTime();
	void SetPreset(int32 Hour, int32 Minute);
	void AddRelativeTime(int32 Seconds);
	void ApplyWeather(const FString& WeatherType, bool bSpecial);
	void ApplyAllowedWeathers();
	void Respawn(bool bSpectator);
	void Close();
	void RefreshStatus();

	UDevToolsComponent* Tools = nullptr;
	TSharedPtr<STextBlock> StatusText;
	TSharedPtr<STextBlock> HourText;
	TSharedPtr<STextBlock> MinuteText;
	TSharedPtr<SSlider> HourSlider;
	TSharedPtr<SSlider> MinuteSlider;
	TSharedPtr<SSpinBox<int32>> TransitionSpinBox;
	TMap<FString, TSharedPtr<SCheckBox>> AllowedWeatherChecks;

	int32 SelectedHour = 12;
	int32 SelectedMinute = 0;
	int32 TransitionSeconds = 0;
};
