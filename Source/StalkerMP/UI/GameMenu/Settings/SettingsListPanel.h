#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "CommonListView.h"
#include "SettingItems.h"
#include "SettingsListPanel.generated.h"

class ABasePlayerController;
class UCommonTextBlock;
enum class ESettingsType : uint8;

/**
 * CommonListView subclass that maps each USettingItemBase subclass to its dedicated Entry Widget Blueprint.
 * Style and layout of each row type are customized purely in UMG Blueprints / CommonUI styles.
 */
UCLASS()
class STALKERMP_API UStalkerSettingsListView : public UCommonListView
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings")
	TMap<TSubclassOf<USettingItemBase>, TSubclassOf<UUserWidget>> EntryWidgetClassMap;

protected:
	virtual UUserWidget& OnGenerateEntryWidgetInternal(UObject* Item, TSubclassOf<UUserWidget> DesiredEntryClass,
		const TSharedRef<STableViewBase>& OwnerTable) override;
};

/**
 * Reusable CommonUI tab panel for all Settings categories (General, Video, Sound, Controls).
 */
UCLASS(Abstract, Blueprintable)
class STALKERMP_API USettingsListPanel : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeOnActivated() override;

	UFUNCTION(BlueprintCallable, Category = "Settings")
	virtual void SetPlayerController(ABasePlayerController* ThePlayerController) { PlayerController = ThePlayerController; }

	/** Refreshes all bound items without writing back to settings. */
	void RefreshAllItems();

protected:
	/** Subclasses populate SettingItems here once on construction. */
	virtual void BuildSettingItems() {}

	/** Called when the panel becomes active so subclasses can sync live values without rewriting config. */
	virtual void SyncFromSettings();

	USettingItemHeader* AddHeader(const FText& Title);
	USettingItemDiscrete* AddDiscrete(const FText& Name, const FText& Description, TArray<FText> Options,
		TFunction<int32()> Getter, TFunction<void(int32)> Setter, TFunction<bool()> IsEnabledGetter = nullptr);
	USettingItemScalar* AddScalar(const FText& Name, const FText& Description, float MinValue, float MaxValue,
		float StepSize, bool bIsInteger, const FText& UnitSuffix, TFunction<float()> Getter, TFunction<void(float)> Setter,
		TFunction<bool()> IsEnabledGetter = nullptr);
	USettingItemToggle* AddToggle(const FText& Name, const FText& Description,
		TFunction<bool()> Getter, TFunction<void(bool)> Setter, TFunction<bool()> IsEnabledGetter = nullptr);
	USettingItemKeybind* AddKeybind(const FText& Name, const FText& Description, EPlayerAction Action,
		TFunction<FInputChord(bool)> Getter, TFunction<void(const FInputChord&, const FInputChord&)> Setter);
	USettingItemAction* AddAction(const FText& Name, const FText& Description, const FText& ActionLabel,
		TFunction<void()> OnExecute, TFunction<bool()> IsEnabledGetter = nullptr);

	void ApplyIntSetting(ESettingsType Type, const FString& Key, int32 Value);
	void ApplyFloatSetting(ESettingsType Type, const FString& Key, float Value);

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UStalkerSettingsListView> ListView_Settings;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Text_DescriptionTitle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Text_DescriptionBody;

	UPROPERTY()
	TObjectPtr<ABasePlayerController> PlayerController;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USettingItemBase>> SettingItems;

private:
	void HandleItemHovered(UObject* Item, bool bIsHovered);
	void HandleItemSelectionChanged(UObject* Item);
	void UpdateDescriptionPanel(const USettingItemBase* Item);

	bool bItemsBuilt = false;
};
