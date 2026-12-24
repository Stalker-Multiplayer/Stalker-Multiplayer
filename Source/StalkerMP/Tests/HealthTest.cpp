#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Components/ActorTestSpawner.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Health/HealthComponent.h"
#include "StalkerMP/Health/ZoneHealthEffects.h"
#include "StalkerMP/Health/ZoneHealthSet.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffectComponents/TargetTagRequirementsGameplayEffectComponent.h"
#include "GameFramework/Controller.h"
#include <limits>

TEST_CLASS_WITH_FLAGS(InstantEffects, "StalkerMP.Health", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
{
	FActorTestSpawner Spawner;
	APlayerCharacter* Body = nullptr;
	UHealthComponent* Health = nullptr;
	UAbilitySystemComponent* ASC = nullptr;
	static constexpr float Tolerance = 0.001f;

	BEFORE_EACH()
	{
		UClass* Class = LoadClass<APlayerCharacter>(nullptr,
			TEXT("/Game/Pawns/PlayerCharacter/PlayerCharacterBP.PlayerCharacterBP_C"));
		ASSERT_THAT(IsNotNull(Class));
		Body = &Spawner.SpawnActor<APlayerCharacter>({}, Class);
		Health = Body->GetHealthComponent();
		ASC = Body->GetAbilitySystemComponent();
		ASSERT_THAT(IsNotNull(Health));
		ASSERT_THAT(IsNotNull(ASC));
		ASSERT_THAT(IsNotNull(ASC->GetSet<UZoneHealthSet>()));
	}

	APlayerCharacter& SpawnOtherBody()
	{
		return Spawner.SpawnActorAt<APlayerCharacter>(FVector(500, 0, 0), FRotator::ZeroRotator, {}, Body->GetClass());
	}

	TEST_METHOD(BodyOwnsHealthAtBlueprintMaximum)
	{
		ASSERT_THAT(IsTrue(ASC->GetOwnerActor() == Body));
		ASSERT_THAT(IsTrue(ASC->GetAvatarActor() == Body));
		ASSERT_THAT(IsNear(100.f, Body->GetHealth(), Tolerance));
		ASSERT_THAT(IsNear(100.f, Body->GetMaxHealth(), Tolerance));
		ASSERT_THAT(IsNear(0.f, Health->TryHeal(10.f), Tolerance));
	}

	TEST_METHOD(FractionalDamageMatchesSingleDose)
	{
		for (int32 Index = 0; Index < 10; ++Index)
		{
			Health->TryApplyDamage(0.2f);
		}
		auto& Other = SpawnOtherBody();
		Other.GetHealthComponent()->TryApplyDamage(2.f);
		ASSERT_THAT(IsNear(98.f, Other.GetHealth(), Tolerance));
		ASSERT_THAT(IsNear(Other.GetHealth(), Body->GetHealth(), Tolerance));
		ASSERT_THAT(IsNear(0.f, ASC->GetNumericAttribute(UZoneHealthSet::GetDamageAttribute()), Tolerance));
	}

	TEST_METHOD(EffectPreservesContextAndRejectsReentry)
	{
		auto& Source = SpawnOtherBody();
		const FGameplayTag DamageTypeTag = ZoneGameplayTags::Damage_Type_Bullet;
		int32 Applications = 0;
		const FDelegateHandle Applied = ASC->OnGameplayEffectAppliedDelegateToSelf.AddLambda(
			[&](UAbilitySystemComponent*, const FGameplayEffectSpec& Spec, FActiveGameplayEffectHandle)
			{
				++Applications;
				const FGameplayEffectContextHandle& Context = Spec.GetContext();
				ASSERT_THAT(IsNull(Context.GetInstigator()));
				ASSERT_THAT(IsTrue(Context.GetEffectCauser() == &Source));
				ASSERT_THAT(IsTrue(Spec.GetDynamicAssetTags().HasTagExact(DamageTypeTag)));
				if (Applications == 1)
				{
					ASSERT_THAT(IsNear(0.f, Health->TryHeal(1.f), Tolerance));
				}
			});
		Health->TryApplyDamage(2.f, nullptr, &Source, DamageTypeTag);
		ASC->OnGameplayEffectAppliedDelegateToSelf.Remove(Applied);
		ASSERT_THAT(AreEqual(1, Applications));
		ASSERT_THAT(IsNear(98.f, Body->GetHealth(), Tolerance));
	}

	TEST_METHOD(DamageTypeTagAndOnDamageAppliedDelegate)
	{
		auto& Source = SpawnOtherBody();
		int32 CallbackCount = 0;
		float LastDamage = 0.f;
		AActor* LastCauser = nullptr;
		AController* LastInstigator = nullptr;
		FGameplayTag LastTag;

		const FDelegateHandle Handle = Health->OnDamageApplied.AddLambda(
			[&](float ActualDamage, AActor* DamageCauser, AController* InstigatedBy, FGameplayTag DamageTypeTag)
			{
				++CallbackCount;
				LastDamage = ActualDamage;
				LastCauser = DamageCauser;
				LastInstigator = InstigatedBy;
				LastTag = DamageTypeTag;
			});

		ASSERT_THAT(IsNear(15.f, Health->TryApplyDamage(15.f, nullptr, &Source, ZoneGameplayTags::Damage_Type_Bullet), Tolerance));
		ASSERT_THAT(AreEqual(1, CallbackCount));
		ASSERT_THAT(IsNear(15.f, LastDamage, Tolerance));
		ASSERT_THAT(IsTrue(LastCauser == &Source));
		ASSERT_THAT(IsNull(LastInstigator));
		ASSERT_THAT(IsTrue(LastTag == ZoneGameplayTags::Damage_Type_Bullet));

		ASSERT_THAT(IsNear(10.f, Health->TryApplyDamage(10.f, nullptr, Body, ZoneGameplayTags::Damage_Type_Fall), Tolerance));
		ASSERT_THAT(AreEqual(2, CallbackCount));
		ASSERT_THAT(IsNear(10.f, LastDamage, Tolerance));
		ASSERT_THAT(IsTrue(LastCauser == Body));
		ASSERT_THAT(IsTrue(LastTag == ZoneGameplayTags::Damage_Type_Fall));

		// Healing and invalid damage must not trigger OnDamageApplied.
		Health->TryHeal(5.f, Body);
		Health->TryApplyDamage(0.f, nullptr, &Source, ZoneGameplayTags::Damage_Type_Bullet);
		ASSERT_THAT(AreEqual(2, CallbackCount));

		Health->OnDamageApplied.Remove(Handle);
	}

	TEST_METHOD(InvalidAmountsLeaveHealthUnchanged)
	{
		Health->TryApplyDamage(2.f);
		for (float Invalid : { 0.f, -1.f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity() })
		{
			ASSERT_THAT(IsNear(0.f, Health->TryApplyDamage(Invalid), Tolerance));
			ASSERT_THAT(IsNear(0.f, Health->TryHeal(Invalid), Tolerance));
		}
		Body->Heal(-1);
		ASSERT_THAT(IsNear(98.f, Body->GetHealth(), Tolerance));
	}

	TEST_METHOD(DirectDamageEffectAppliesAndTriggersDeathOnce)
	{
		auto& Source = SpawnOtherBody();
		int32 Deaths = 0;
		Health->OnOutOfHealth.BindLambda([&](AController* Instigator, AActor* Causer)
		{
			++Deaths;
			ASSERT_THAT(IsNull(Instigator));
			ASSERT_THAT(IsTrue(Causer == &Source));
			ASSERT_THAT(IsNear(0.f, Body->GetHealth(), Tolerance));
		});

		const auto ApplyDirectDamage = [&](float Amount)
		{
			FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
			Context.AddInstigator(nullptr, &Source);
			const FGameplayEffectSpecHandle External = ASC->MakeOutgoingSpec(UZoneDamageEffect::StaticClass(), 1.f, Context);
			ASSERT_THAT(IsTrue(External.IsValid()));
			External.Data->SetSetByCallerMagnitude(ZoneGameplayTags::Data_Damage, Amount);
			ASC->ApplyGameplayEffectSpecToSelf(*External.Data.Get());
		};

		ApplyDirectDamage(50.f);
		ASSERT_THAT(IsNear(50.f, Body->GetHealth(), Tolerance));
		ASSERT_THAT(AreEqual(0, Deaths));

		ApplyDirectDamage(60.f);
		ASSERT_THAT(IsNear(0.f, Body->GetHealth(), Tolerance));
		ASSERT_THAT(AreEqual(1, Deaths));

		ApplyDirectDamage(10.f);
		ASSERT_THAT(IsNear(0.f, Body->GetHealth(), Tolerance));
		ASSERT_THAT(AreEqual(1, Deaths));
		Health->OnOutOfHealth.Unbind();
	}

	TEST_METHOD(ImmunityTagBlocksMatchingGameplayEffect)
	{
		UGameplayEffect* RadiationEffect = NewObject<UGameplayEffect>(GetTransientPackage(), NAME_None, RF_Transient);
		RadiationEffect->DurationPolicy = EGameplayEffectDurationType::Instant;
		FGameplayModifierInfo Modifier;
		Modifier.Attribute = UZoneHealthSet::GetDamageAttribute();
		Modifier.ModifierOp = EGameplayModOp::AddBase;
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(25.f));
		RadiationEffect->Modifiers.Add(Modifier);

		UTargetTagRequirementsGameplayEffectComponent& Requirements =
			RadiationEffect->AddComponent<UTargetTagRequirementsGameplayEffectComponent>();
		Requirements.ApplicationTagRequirements.IgnoreTags.AddTag(ZoneGameplayTags::Immunity_Hazard_Radiation);
		Requirements.OngoingTagRequirements.IgnoreTags.AddTag(ZoneGameplayTags::Immunity_Hazard_Radiation);

		ASC->AddLooseGameplayTag(ZoneGameplayTags::Immunity_Hazard_Radiation);
		FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
		ASC->ApplyGameplayEffectToSelf(RadiationEffect, 1.f, Context);
		ASSERT_THAT(IsNear(100.f, Body->GetHealth(), Tolerance));

		ASC->RemoveLooseGameplayTag(ZoneGameplayTags::Immunity_Hazard_Radiation);
		ASC->ApplyGameplayEffectToSelf(RadiationEffect, 1.f, Context);
		ASSERT_THAT(IsNear(75.f, Body->GetHealth(), Tolerance));
	}

	TEST_METHOD(HealingReturnsOnlyRestoredHealth)
	{
		Health->TryApplyDamage(2.f);
		ASSERT_THAT(IsNear(0.25f, Health->TryHeal(0.25f), Tolerance));
		ASSERT_THAT(IsNear(1.75f, Health->TryHeal(50.f), Tolerance));
		ASSERT_THAT(IsNear(100.f, Body->GetHealth(), Tolerance));
		ASSERT_THAT(IsNear(0.f, ASC->GetNumericAttribute(UZoneHealthSet::GetHealingAttribute()), Tolerance));
	}

	TEST_METHOD(DeathCommitsOnceBeforeNotification)
	{
		auto& Source = SpawnOtherBody();
		int32 Deaths = 0;
		// The network test exercises the real death handler and loot container.
		Health->OnOutOfHealth.BindLambda([&](AController* Instigator, AActor* Causer)
		{
			++Deaths;
			ASSERT_THAT(IsNull(Instigator));
			ASSERT_THAT(IsTrue(Causer == &Source));
			ASSERT_THAT(IsNear(0.f, Body->GetHealth(), Tolerance));
			ASSERT_THAT(IsNear(0.f, Health->TryHeal(5.f), Tolerance));
		});
		const float Applied = Health->TryApplyDamage(150.f, nullptr, &Source);
		const float Repeated = Health->TryApplyDamage(1.f);
		Body->Heal(10);
		Health->OnOutOfHealth.Unbind();
		ASSERT_THAT(IsNear(100.f, Applied, Tolerance));
		ASSERT_THAT(IsNear(0.f, Repeated, Tolerance));
		ASSERT_THAT(IsNear(0.f, Body->GetHealth(), Tolerance));
		ASSERT_THAT(AreEqual(1, Deaths));
	}
};

#endif
