#include "HealthComponent.h"

#include "ZoneHealthEffects.h"
#include "ZoneHealthSet.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Hazards/ZoneHazardEffects.h"
#include "StalkerMP/StalkerMP.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

UHealthComponent::UHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UHealthComponent::InitializeHealth(UAbilitySystemComponent& AbilitySystem, UZoneHealthSet& HealthSet, int32 InitialMaxHealth)
{
	if (!IsValid(GetOwner()) || !GetOwner()->HasAuthority() || Attributes)
	{
		return;
	}

	// ASC initializes its actor info and discovers the body's default subobjects before PostInitializeComponents.
	int32 HealthSetCount = 0;
	for (const UAttributeSet* Set : AbilitySystem.GetSpawnedAttributes())
	{
		if (IsValid(Set) && Set->IsA<UZoneHealthSet>())
		{
			++HealthSetCount;
		}
	}
	if (!ensureAlwaysMsgf(HealthSetCount == 1 && AbilitySystem.GetSet<UZoneHealthSet>() == &HealthSet
		&& AbilitySystem.GetOwnerActor() == GetOwner() && AbilitySystem.GetAvatarActor() == GetOwner()
		&& OnOutOfHealth.IsBound(), TEXT("Invalid health setup for %s"), *GetNameSafe(GetOwner())))
	{
		return;
	}

	Attributes = &HealthSet;
	OutOfHealthHandle = Attributes->OnOutOfHealth.AddUObject(this, &UHealthComponent::HandleOutOfHealth);
	RadiationChangedHandle = AbilitySystem.GetGameplayAttributeValueChangeDelegate(UZoneHealthSet::GetRadiationAttribute())
		.AddUObject(this, &UHealthComponent::HandleRadiationChanged);
	const float Maximum = static_cast<float>(FMath::Max(1, InitialMaxHealth));
	AbilitySystem.SetNumericAttributeBase(UZoneHealthSet::GetMaxHealthAttribute(), Maximum);
	AbilitySystem.SetNumericAttributeBase(UZoneHealthSet::GetHealthAttribute(), Maximum);
	AbilitySystem.SetNumericAttributeBase(UZoneHealthSet::GetRadiationAttribute(), 0.f);
	AbilitySystem.SetNumericAttributeBase(UZoneHealthSet::GetRadiationResistanceAttribute(), 0.f);
	UE_LOG(LogStalkerPlayer, Verbose, TEXT("Health initialized body=%s max=%g"), *GetNameSafe(GetOwner()), Maximum);
}

void UHealthComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RemoveRadiationSicknessEffect();
	if (Attributes)
	{
		if (UAbilitySystemComponent* AbilitySystem = Attributes->GetOwningAbilitySystemComponent();
			IsValid(AbilitySystem) && RadiationChangedHandle.IsValid())
		{
			AbilitySystem->GetGameplayAttributeValueChangeDelegate(UZoneHealthSet::GetRadiationAttribute())
				.Remove(RadiationChangedHandle);
		}
		RadiationChangedHandle.Reset();
		Attributes->OnOutOfHealth.Remove(OutOfHealthHandle);
		OutOfHealthHandle.Reset();
	}
	OnOutOfHealth.Unbind();
	OnDamageApplied.Clear();
	Attributes = nullptr;
	Super::EndPlay(EndPlayReason);
}

void UHealthComponent::HandleOutOfHealth(AController* InstigatedBy, AActor* DamageCauser)
{
	RemoveRadiationSicknessEffect();
	if (bApplyingChange && PendingInstigator.IsValid())
	{
		InstigatedBy = PendingInstigator.Get();
	}
	OnOutOfHealth.ExecuteIfBound(InstigatedBy, DamageCauser);
}

void UHealthComponent::HandleRadiationChanged(const FOnAttributeChangeData& Data)
{
	UpdateRadiationSicknessEffect(Data.NewValue);
}

void UHealthComponent::UpdateRadiationSicknessEffect(float CurrentRadiation)
{
	AActor* Body = GetOwner();
	if (!IsValid(Body) || !Body->HasAuthority() || !Attributes)
	{
		return;
	}

	if (CurrentRadiation <= KINDA_SMALL_NUMBER || Attributes->GetHealth() <= 0.f)
	{
		RemoveRadiationSicknessEffect();
		return;
	}

	UAbilitySystemComponent* AbilitySystem = Attributes->GetOwningAbilitySystemComponent();
	if (!IsValid(AbilitySystem) || AbilitySystem->GetAvatarActor() != Body)
	{
		return;
	}

	if (RadiationSicknessHandle.IsValid() && AbilitySystem->GetActiveGameplayEffect(RadiationSicknessHandle) != nullptr)
	{
		return;
	}

	FGameplayEffectContextHandle Context = AbilitySystem->MakeEffectContext();
	Context.AddSourceObject(this);
	const FGameplayEffectSpecHandle Spec = AbilitySystem->MakeOutgoingSpec(UZoneRadiationSicknessEffect::StaticClass(), 1.f, Context);
	if (Spec.IsValid())
	{
		RadiationSicknessHandle = AbilitySystem->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	}
}

void UHealthComponent::RemoveRadiationSicknessEffect()
{
	if (!RadiationSicknessHandle.IsValid())
	{
		return;
	}

	if (Attributes)
	{
		if (UAbilitySystemComponent* AbilitySystem = Attributes->GetOwningAbilitySystemComponent(); IsValid(AbilitySystem))
		{
			AbilitySystem->RemoveActiveGameplayEffect(RadiationSicknessHandle);
		}
	}
	RadiationSicknessHandle.Invalidate();
}

float UHealthComponent::TryApplyDamage(float Amount, AController* InstigatedBy, AActor* DamageCauser, FGameplayTag DamageTypeTag)
{
	return Apply(EChange::Damage, Amount, InstigatedBy, DamageCauser, DamageTypeTag);
}

float UHealthComponent::TryHeal(float Amount, AActor* Source)
{
	return Apply(EChange::Healing, Amount, nullptr, Source, FGameplayTag());
}

float UHealthComponent::TryRemoveRadiation(float Amount, AActor* Source)
{
	AActor* Body = GetOwner();
	if (!IsValid(Body) || !Body->HasAuthority() || Body->IsActorBeingDestroyed() || !Attributes || !GetWorld())
	{
		return 0.f;
	}

	const float Previous = Attributes->GetRadiation();
	if (Attributes->GetHealth() <= 0.f || Previous <= 0.f || !FMath::IsFinite(Amount) || Amount <= 0.f)
	{
		return 0.f;
	}

	UAbilitySystemComponent* AbilitySystem = Attributes->GetOwningAbilitySystemComponent();
	if (!IsValid(AbilitySystem) || AbilitySystem->GetAvatarActor() != Body)
	{
		return 0.f;
	}

	FGameplayEffectContextHandle Context = AbilitySystem->MakeEffectContext();
	Context.AddInstigator(Body, Source);
	const FGameplayEffectSpecHandle Spec = AbilitySystem->MakeOutgoingSpec(UZoneAntiradEffect::StaticClass(), 1.f, Context);
	if (!Spec.IsValid())
	{
		return 0.f;
	}
	Spec.Data->SetSetByCallerMagnitude(ZoneGameplayTags::Data_RadiationRemoval, -Amount);

	const FActiveGameplayEffectHandle Result = AbilitySystem->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	if (!Attributes || !IsValid(Body) || Body->IsActorBeingDestroyed() || !Result.WasSuccessfullyApplied())
	{
		return 0.f;
	}

	const float Current = Attributes->GetRadiation();
	return FMath::Max(0.f, Previous - Current);
}

float UHealthComponent::Apply(EChange Change, float Amount, AController* InstigatedBy, AActor* Source, FGameplayTag DamageTypeTag)
{
	AActor* Body = GetOwner();
	if (!IsValid(Body) || !Body->HasAuthority() || Body->IsActorBeingDestroyed() || !Attributes || !GetWorld())
	{
		return 0.f;
	}

	const uint32 Id = ++RequestId;
	const bool bDamage = Change == EChange::Damage;
	const float Previous = Attributes->GetHealth();
	const auto LogRequest = [&](const TCHAR* Result, float Current)
	{
		UE_LOG(LogStalkerPlayer, Verbose,
			TEXT("Health body=%s id=%u time=%.3f change=%s amount=%g instigator=%s source=%s type=%s old=%g new=%g result=%s"),
			*Body->GetName(), Id, GetWorld()->GetTimeSeconds(), bDamage ? TEXT("damage") : TEXT("healing"), Amount,
			*GetNameSafe(InstigatedBy), *GetNameSafe(Source),
			DamageTypeTag.IsValid() ? *DamageTypeTag.ToString() : TEXT("None"), Previous, Current, Result);
	};

	if (bApplyingChange || Previous <= 0.f || !FMath::IsFinite(Amount) || Amount <= 0.f
		|| (!bDamage && Previous >= Attributes->GetMaxHealth()))
	{
		LogRequest(TEXT("rejected"), Previous);
		return 0.f;
	}

	UAbilitySystemComponent* AbilitySystem = Attributes->GetOwningAbilitySystemComponent();
	if (!IsValid(AbilitySystem) || AbilitySystem->GetAvatarActor() != Body)
	{
		LogRequest(TEXT("no-avatar"), Previous);
		return 0.f;
	}

	TGuardValue<bool> Applying(bApplyingChange, true);
	TGuardValue<TWeakObjectPtr<AController>> RequestInstigator(PendingInstigator, bDamage ? InstigatedBy : nullptr);
	// MakeEffectContext defaults to the target ASC's owner. Environmental damage has no instigator.
	AActor* Initiator = nullptr;
	if (IsValid(InstigatedBy))
	{
		APawn* Pawn = InstigatedBy->GetPawn();
		Initiator = IsValid(Pawn) ? static_cast<AActor*>(Pawn) : InstigatedBy;
	}
	FGameplayEffectContextHandle Context = AbilitySystem->MakeEffectContext();
	Context.AddInstigator(bDamage ? Initiator : Body, Source);

	const TSubclassOf<UGameplayEffect> Effect = bDamage ? UZoneDamageEffect::StaticClass() : UZoneHealEffect::StaticClass();
	const FGameplayEffectSpecHandle Spec = AbilitySystem->MakeOutgoingSpec(Effect, 1.f, Context);
	if (!Spec.IsValid())
	{
		LogRequest(TEXT("invalid-spec"), Previous);
		return 0.f;
	}
	Spec.Data->SetSetByCallerMagnitude(bDamage ? ZoneHealth::Damage : ZoneHealth::Healing, Amount);
	if (bDamage && DamageTypeTag.IsValid())
	{
		Spec.Data->AddDynamicAssetTag(DamageTypeTag);
	}

	const FActiveGameplayEffectHandle Result = AbilitySystem->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	if (!Attributes || !IsValid(Body) || Body->IsActorBeingDestroyed())
	{
		return 0.f;
	}
	const float Current = Attributes->GetHealth();
	const float Delta = bDamage ? Previous - Current : Current - Previous;
	if (!Result.WasSuccessfullyApplied() || Delta <= 0.f)
	{
		LogRequest(TEXT("unchanged"), Current);
		return 0.f;
	}

	LogRequest(TEXT("applied"), Current);
	if (bDamage)
	{
		OnDamageApplied.Broadcast(Delta, Source, InstigatedBy, DamageTypeTag);
	}
	return Delta;
}
