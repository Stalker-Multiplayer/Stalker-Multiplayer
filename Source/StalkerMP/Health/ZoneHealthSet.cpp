#include "ZoneHealthSet.h"

#include "AbilitySystemComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

void UZoneHealthSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UZoneHealthSet, Health, COND_OwnerOnly, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UZoneHealthSet, MaxHealth, COND_OwnerOnly, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UZoneHealthSet, Radiation, COND_OwnerOnly, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UZoneHealthSet, RadiationResistance, COND_OwnerOnly, REPNOTIFY_Always);
}

void UZoneHealthSet::OnRep_Health(const FGameplayAttributeData& OldHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UZoneHealthSet, Health, OldHealth);
}

void UZoneHealthSet::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UZoneHealthSet, MaxHealth, OldMaxHealth);
}

void UZoneHealthSet::OnRep_Radiation(const FGameplayAttributeData& OldRadiation)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UZoneHealthSet, Radiation, OldRadiation);
}

void UZoneHealthSet::OnRep_RadiationResistance(const FGameplayAttributeData& OldRadiationResistance)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UZoneHealthSet, RadiationResistance, OldRadiationResistance);
}

void UZoneHealthSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);
	ClampAttribute(Attribute, NewValue);
}

void UZoneHealthSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	ClampAttribute(Attribute, NewValue);
}

void UZoneHealthSet::ClampAttribute(const FGameplayAttribute& Attribute, float& Value) const
{
	if (Attribute == GetMaxHealthAttribute())
	{
		Value = FMath::Max(1.f, FMath::IsFinite(Value) ? Value : GetMaxHealth());
	}
	else if (Attribute == GetHealthAttribute())
	{
		// During initial replication the owner can receive health before the maximum.
		Value = FMath::Max(0.f, FMath::IsFinite(Value) ? Value : GetHealth());
		if (GetMaxHealth() > 0.f)
		{
			Value = FMath::Min(Value, GetMaxHealth());
		}
	}
	else if (Attribute == GetRadiationAttribute())
	{
		Value = FMath::Clamp(FMath::IsFinite(Value) ? Value : GetRadiation(), 0.f, MaxRadiation);
	}
	else if (Attribute == GetRadiationResistanceAttribute())
	{
		Value = FMath::Clamp(FMath::IsFinite(Value) ? Value : GetRadiationResistance(), 0.f, 1.f);
	}
}

bool UZoneHealthSet::PreGameplayEffectExecute(FGameplayEffectModCallbackData& Data)
{
	const FGameplayModifierEvaluatedData& Mod = Data.EvaluatedData;
	if (!Super::PreGameplayEffectExecute(Data)
		|| !Data.Target.IsOwnerActorAuthoritative() || GetHealth() <= 0.f
		|| Mod.ModifierOp != EGameplayModOp::AddBase
		|| !FMath::IsFinite(Mod.Magnitude))
	{
		return false;
	}

	if (Mod.Attribute == GetRadiationAttribute())
	{
		return !FMath::IsNearlyZero(Mod.Magnitude);
	}

	if ((Mod.Attribute == GetDamageAttribute() || Mod.Attribute == GetHealingAttribute()) && Mod.Magnitude > 0.f)
	{
		return true;
	}

	return false;
}

void UZoneHealthSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	const FGameplayAttribute& Input = Data.EvaluatedData.Attribute;
	if (Input == GetRadiationAttribute())
	{
		const float Clamped = FMath::Clamp(GetRadiation(), 0.f, MaxRadiation);
		Data.Target.SetNumericAttributeBase(GetRadiationAttribute(), Clamped);
		return;
	}

	const bool bDamage = Input == GetDamageAttribute();
	const float Amount = bDamage ? Damage.GetCurrentValue() : Healing.GetCurrentValue();
	Data.Target.SetNumericAttributeBase(Input, 0.f);

	const float Previous = GetHealth();
	if (Previous > 0.f && FMath::IsFinite(Amount) && Amount > 0.f)
	{
		const float Next = FMath::Clamp(Previous + (bDamage ? -Amount : Amount), 0.f, GetMaxHealth());
		Data.Target.SetNumericAttributeBase(GetHealthAttribute(), Next);
		if (bDamage && Next <= 0.f && Data.Target.IsOwnerActorAuthoritative())
		{
			const FGameplayEffectContextHandle& Context = Data.EffectSpec.GetContext();
			AActor* RawInstigator = Context.GetInstigator();
			AController* InstigatedBy = Cast<AController>(RawInstigator);
			if (!InstigatedBy)
			{
				if (const APawn* InstigatorPawn = Cast<APawn>(RawInstigator))
				{
					InstigatedBy = InstigatorPawn->GetController();
				}
			}
			OnOutOfHealth.Broadcast(InstigatedBy, Context.GetEffectCauser());
		}
	}
}
