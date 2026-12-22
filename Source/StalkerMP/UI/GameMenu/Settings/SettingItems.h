#pragma once

#include "CoreMinimal.h"
#include "Framework/Commands/InputChord.h"
#include "StalkerMP/DataClasses/GlobalEnums.h"
#include "UObject/Object.h"
#include "SettingItems.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnSettingItemChanged);

UCLASS(Abstract, BlueprintType)
class STALKERMP_API USettingItemBase : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Settings")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Settings")
	FText Description;

	TFunction<bool()> IsEnabledGetter;

	FOnSettingItemChanged OnValueChanged;

	bool IsSettingEnabled() const
	{
		return !IsEnabledGetter || IsEnabledGetter();
	}

	void NotifyValueChanged()
	{
		OnValueChanged.Broadcast();
	}
};

UCLASS(BlueprintType)
class STALKERMP_API USettingItemHeader : public USettingItemBase
{
	GENERATED_BODY()
};

UCLASS(BlueprintType)
class STALKERMP_API USettingItemDiscrete : public USettingItemBase
{
	GENERATED_BODY()

public:
	TArray<FText> StaticOptions;
	TFunction<void(TArray<FText>&)> OptionsProvider;
	TFunction<int32()> Getter;
	TFunction<void(int32)> Setter;

	void GetOptions(TArray<FText>& OutOptions) const
	{
		OutOptions.Reset();
		if (OptionsProvider)
		{
			OptionsProvider(OutOptions);
		}
		else
		{
			OutOptions = StaticOptions;
		}
	}

	int32 GetSelectedIndex() const
	{
		return Getter ? Getter() : 0;
	}

	void SetSelectedIndex(int32 Index)
	{
		if (Setter)
		{
			Setter(Index);
		}
	}
};

UCLASS(BlueprintType)
class STALKERMP_API USettingItemScalar : public USettingItemBase
{
	GENERATED_BODY()

public:
	float MinValue = 0.0f;
	float MaxValue = 1.0f;
	float StepSize = 0.1f;
	bool bIsInteger = false;
	int32 MaxFractionalDigits = 2;
	FText UnitSuffix;

	TFunction<float()> Getter;
	TFunction<void(float)> Setter;

	float GetValue() const
	{
		return Getter ? Getter() : MinValue;
	}

	void SetValue(float Value)
	{
		const float Clamped = FMath::Clamp(Value, MinValue, MaxValue);
		const float Snapped = bIsInteger ? FMath::RoundToFloat(Clamped) : Clamped;
		if (Setter)
		{
			Setter(Snapped);
		}
	}

	float GetNormalizedValue() const
	{
		const float Range = MaxValue - MinValue;
		if (Range <= KINDA_SMALL_NUMBER)
		{
			return 0.0f;
		}
		return FMath::Clamp((GetValue() - MinValue) / Range, 0.0f, 1.0f);
	}

	float DenormalizeValue(float Normalized) const
	{
		const float Raw = MinValue + FMath::Clamp(Normalized, 0.0f, 1.0f) * (MaxValue - MinValue);
		if (StepSize > KINDA_SMALL_NUMBER)
		{
			const float Stepped = MinValue + FMath::RoundToFloat((Raw - MinValue) / StepSize) * StepSize;
			return FMath::Clamp(bIsInteger ? FMath::RoundToFloat(Stepped) : Stepped, MinValue, MaxValue);
		}
		return FMath::Clamp(bIsInteger ? FMath::RoundToFloat(Raw) : Raw, MinValue, MaxValue);
	}

	FText FormatValue(float Value) const;
};

UCLASS(BlueprintType)
class STALKERMP_API USettingItemToggle : public USettingItemBase
{
	GENERATED_BODY()

public:
	FText OnText = NSLOCTEXT("StalkerSettings", "ToggleOn", "On");
	FText OffText = NSLOCTEXT("StalkerSettings", "ToggleOff", "Off");

	TFunction<bool()> Getter;
	TFunction<void(bool)> Setter;

	bool GetValue() const
	{
		return Getter ? Getter() : false;
	}

	void SetValue(bool bValue)
	{
		if (Setter)
		{
			Setter(bValue);
		}
	}
};

UCLASS(BlueprintType)
class STALKERMP_API USettingItemKeybind : public USettingItemBase
{
	GENERATED_BODY()

public:
	EPlayerAction Action = EPlayerAction::MoveForward;
	TFunction<FInputChord(bool /*bSecondary*/)> Getter;
	TFunction<void(const FInputChord& /*Primary*/, const FInputChord& /*Secondary*/)> Setter;

	FInputChord GetKey(bool bSecondary) const
	{
		return Getter ? Getter(bSecondary) : FInputChord();
	}

	void SetKeys(const FInputChord& Primary, const FInputChord& Secondary)
	{
		if (Setter)
		{
			Setter(Primary, Secondary);
		}
	}
};

UCLASS(BlueprintType)
class STALKERMP_API USettingItemAction : public USettingItemBase
{
	GENERATED_BODY()

public:
	FText ActionLabel;
	TFunction<FText()> ActionLabelGetter;
	TFunction<void()> OnExecute;

	FText GetActionLabel() const
	{
		return ActionLabelGetter ? ActionLabelGetter() : ActionLabel;
	}

	void Execute()
	{
		if (OnExecute)
		{
			OnExecute();
		}
	}
};
