#include "HealthComponent.h"

#include "ZoneHealthEffects.h"
#include "ZoneHealthSet.h"
#include "StalkerMP/StalkerMP.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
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
	const float Maximum = static_cast<float>(FMath::Max(1, InitialMaxHealth));
	AbilitySystem.SetNumericAttributeBase(UZoneHealthSet::GetMaxHealthAttribute(), Maximum);
	AbilitySystem.SetNumericAttributeBase(UZoneHealthSet::GetHealthAttribute(), Maximum);
	UE_LOG(LogStalkerPlayer, Verbose, TEXT("Health initialized body=%s max=%g"), *GetNameSafe(GetOwner()), Maximum);
}

void UHealthComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	OnOutOfHealth.Unbind();
	Attributes = nullptr;
	Super::EndPlay(EndPlayReason);
}

float UHealthComponent::TryApplyDamage(float Amount, AController* InstigatedBy, AActor* DamageCauser, const UDamageType* DamageType)
{
	return Apply(EChange::Damage, Amount, InstigatedBy, DamageCauser, DamageType);
}

float UHealthComponent::TryHeal(float Amount, AActor* Source)
{
	return Apply(EChange::Healing, Amount, nullptr, Source, nullptr);
}

float UHealthComponent::Apply(EChange Change, float Amount, AController* InstigatedBy, AActor* Source, const UDamageType* DamageType)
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
			*GetNameSafe(InstigatedBy), *GetNameSafe(Source), *GetNameSafe(DamageType), Previous, Current, Result);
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
	// MakeEffectContext defaults to the target ASC's owner. Environmental damage has no instigator.
	AActor* Initiator = nullptr;
	if (IsValid(InstigatedBy))
	{
		APawn* Pawn = InstigatedBy->GetPawn();
		Initiator = IsValid(Pawn) ? static_cast<AActor*>(Pawn) : InstigatedBy;
	}
	FGameplayEffectContextHandle Context = AbilitySystem->MakeEffectContext();
	Context.AddInstigator(bDamage ? Initiator : Body, Source);
	if (DamageType)
	{
		Context.AddSourceObject(DamageType);
	}

	const TSubclassOf<UGameplayEffect> Effect = bDamage ? UZoneDamageEffect::StaticClass() : UZoneHealEffect::StaticClass();
	const FGameplayEffectSpecHandle Spec = AbilitySystem->MakeOutgoingSpec(Effect, 1.f, Context);
	if (!Spec.IsValid())
	{
		LogRequest(TEXT("invalid-spec"), Previous);
		return 0.f;
	}
	Spec.Data->SetSetByCallerMagnitude(bDamage ? ZoneHealth::Damage : ZoneHealth::Healing, Amount);

	// Instant effects finish synchronously. Keep the original controller even if its pawn changed.
	TGuardValue<const UGameplayEffect*> Pending(Attributes->PendingEffect, Spec.Data->Def.Get());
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
	if (Previous > 0.f && Current <= 0.f)
	{
		OnOutOfHealth.ExecuteIfBound(InstigatedBy, Source);
	}
	return Delta;
}
