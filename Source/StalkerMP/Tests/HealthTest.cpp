#if WITH_DEV_AUTOMATION_TESTS

#include "StalkerMP/Health/HealthComponent.h"
#include "StalkerMP/Health/ZoneHealthEffects.h"
#include "StalkerMP/Health/ZoneHealthSet.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "AbilitySystemComponent.h"
#include "Engine/Engine.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZoneHealthTest, "StalkerMP.Health.InstantEffects",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FZoneHealthTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Test world"), World))
	{
		return false;
	}
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	ON_SCOPE_EXIT
	{
		World->DestroyWorld(false);
		GEngine->DestroyWorldContext(World);
	};
	World->InitializeActorsForPlay(FURL(), true, nullptr);

	// Exercise the real Blueprint defaults, ASC initialization and server entry points.
	UClass* BodyClass = LoadClass<APlayerCharacter>(nullptr,
		TEXT("/Game/Pawns/PlayerCharacter/PlayerCharacterBP.PlayerCharacterBP_C"));
	if (!TestNotNull(TEXT("PlayerCharacterBP"), BodyClass))
	{
		return false;
	}
	APlayerCharacter* First = World->SpawnActor<APlayerCharacter>(BodyClass);
	APlayerCharacter* Second = World->SpawnActor<APlayerCharacter>(BodyClass, FVector(500, 0, 0), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("First body"), First) || !TestNotNull(TEXT("Second body"), Second))
	{
		return false;
	}

	UAbilitySystemComponent* ASC = First->GetAbilitySystemComponent();
	UHealthComponent* Health = First->GetHealthComponent();
	if (!TestNotNull(TEXT("ASC"), ASC) || !TestNotNull(TEXT("Receiver"), Health)
		|| !TestNotNull(TEXT("Registered health set"), ASC->GetSet<UZoneHealthSet>()))
	{
		return false;
	}
	TestTrue(TEXT("Body owns its own ASC"), ASC->GetOwnerActor() == First && ASC->GetAvatarActor() == First);
	TestEqual(TEXT("Blueprint starting HP"), First->GetHealth(), 100.f);
	TestEqual(TEXT("Blueprint maximum"), First->GetMaxHealth(), 100.f);
	TestEqual(TEXT("Full health"), Health->TryHeal(10.f), 0.f);

	for (int32 Index = 0; Index < 10; ++Index)
	{
		Health->TryApplyDamage(0.2f);
	}
	// Inspect the effect as GAS delivered it, independently of the death notification.
	int32 Applications = 0;
	const UDamageType* DamageType = GetDefault<UDamageType>();
	UAbilitySystemComponent* SecondASC = Second->GetAbilitySystemComponent();
	const FDelegateHandle Applied = SecondASC->OnGameplayEffectAppliedDelegateToSelf.AddLambda(
		[&](UAbilitySystemComponent*, const FGameplayEffectSpec& Spec, FActiveGameplayEffectHandle)
		{
			++Applications;
			const FGameplayEffectContextHandle& Context = Spec.GetContext();
			TestNull(TEXT("Environmental effect has no instigator"), Context.GetInstigator());
			TestTrue(TEXT("Direct source in effect context"), Context.GetEffectCauser() == First);
			TestTrue(TEXT("Damage type in effect context"), Context.GetSourceObject() == DamageType);
			if (Applications == 1)
			{
				TestEqual(TEXT("Effect listener cannot re-enter"), Second->GetHealthComponent()->TryHeal(1.f), 0.f);
			}
		});
	Second->GetHealthComponent()->TryApplyDamage(2.f, nullptr, First, DamageType);
	SecondASC->OnGameplayEffectAppliedDelegateToSelf.Remove(Applied);
	TestEqual(TEXT("One instant effect"), Applications, 1);
	TestEqual(TEXT("Single dose"), Second->GetHealth(), 98.f);
	TestTrue(TEXT("Dose independent of step"), FMath::IsNearlyEqual(First->GetHealth(), Second->GetHealth(), 0.001f));
	const float Before = First->GetHealth();
	for (float Invalid : { 0.f, -1.f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity() })
	{
		TestEqual(TEXT("Invalid damage"), Health->TryApplyDamage(Invalid), 0.f);
		TestEqual(TEXT("Invalid healing"), Health->TryHeal(Invalid), 0.f);
	}
	First->Heal(-1);
	TestEqual(TEXT("Rejected requests leave HP unchanged"), First->GetHealth(), Before);

	const FGameplayEffectSpecHandle External = ASC->MakeOutgoingSpec(UZoneDamageEffect::StaticClass(), 1.f, ASC->MakeEffectContext());
	if (TestTrue(TEXT("Damage spec"), External.IsValid()))
	{
		External.Data->SetSetByCallerMagnitude(ZoneHealth::Damage, 50.f);
		ASC->ApplyGameplayEffectSpecToSelf(*External.Data.Get());
		TestEqual(TEXT("Direct effect cannot bypass receiver"), First->GetHealth(), Before);
	}

	TestEqual(TEXT("Fractional healing"), Health->TryHeal(0.25f), 0.25f);
	TestTrue(TEXT("Overheal returns only the amount restored"),
		FMath::IsNearlyEqual(Health->TryHeal(50.f), 1.75f, 0.001f));
	TestEqual(TEXT("Capped health"), First->GetHealth(), 100.f);
	TestEqual(TEXT("No residual damage"), ASC->GetNumericAttribute(UZoneHealthSet::GetDamageAttribute()), 0.f);
	TestEqual(TEXT("No residual healing"), ASC->GetNumericAttribute(UZoneHealthSet::GetHealingAttribute()), 0.f);

	// Isolate the transition from ragdoll and loot. The dedicated test exercises the real death handler.
	int32 Deaths = 0;
	Health->OnOutOfHealth.BindLambda([&](AController* Instigator, AActor* Source)
	{
		++Deaths;
		TestNull(TEXT("Environmental damage has no controller"), Instigator);
		TestTrue(TEXT("Source preserved"), Source == Second);
		TestEqual(TEXT("Zero committed before callback"), First->GetHealth(), 0.f);
		TestEqual(TEXT("Reentrant healing refused"), Health->TryHeal(5.f), 0.f);
	});
	TestEqual(TEXT("Overkill is clamped"), Health->TryApplyDamage(150.f, nullptr, Second), 100.f);
	TestEqual(TEXT("No damage after death"), Health->TryApplyDamage(1.f), 0.f);
	First->Heal(10);
	TestEqual(TEXT("No revival through compatibility API"), First->GetHealth(), 0.f);
	TestEqual(TEXT("Exactly one transition"), Deaths, 1);
	Health->OnOutOfHealth.Unbind();
	return true;
}

#endif
