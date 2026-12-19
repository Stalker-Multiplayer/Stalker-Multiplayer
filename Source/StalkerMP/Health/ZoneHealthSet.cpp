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
}

void UZoneHealthSet::OnRep_Health(const FGameplayAttributeData& OldHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UZoneHealthSet, Health, OldHealth);
}

void UZoneHealthSet::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UZoneHealthSet, MaxHealth, OldMaxHealth);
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
}

bool UZoneHealthSet::PreGameplayEffectExecute(FGameplayEffectModCallbackData& Data)
{
	const FGameplayModifierEvaluatedData& Mod = Data.EvaluatedData;
	if (!Super::PreGameplayEffectExecute(Data)
		|| !Data.Target.IsOwnerActorAuthoritative() || GetHealth() <= 0.f
		|| (Mod.Attribute != GetDamageAttribute() && Mod.Attribute != GetHealingAttribute())
		|| Mod.ModifierOp != EGameplayModOp::AddBase
		|| !FMath::IsFinite(Mod.Magnitude) || Mod.Magnitude <= 0.f)
	{
		return false;
	}
	return true;
}

void UZoneHealthSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	const FGameplayAttribute& Input = Data.EvaluatedData.Attribute;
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
