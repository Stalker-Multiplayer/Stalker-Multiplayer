#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "AbilitySystemComponent.h"
#include "Components/ActorTestSpawner.h"
#include "Components/BoxComponent.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Hazards/ZoneHazardEffects.h"
#include "StalkerMP/Hazards/ZoneHazardVolume.h"
#include "StalkerMP/Health/HealthComponent.h"
#include "StalkerMP/Health/ZoneHealthSet.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"

TEST_CLASS_WITH_FLAGS(RadiationHazards, "StalkerMP.Hazards", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
{
	FActorTestSpawner Spawner;
	APlayerCharacter* Body = nullptr;
	UAbilitySystemComponent* ASC = nullptr;
	AZoneHazardVolume* Hazard = nullptr;
	static constexpr float Tolerance = 0.001f;
	static inline const FVector OutsideLocation = FVector(2000.f, 0.f, 0.f);

	BEFORE_EACH()
	{
		UClass* Class = LoadClass<APlayerCharacter>(nullptr,
			TEXT("/Game/Pawns/PlayerCharacter/PlayerCharacterBP.PlayerCharacterBP_C"));
		ASSERT_THAT(IsNotNull(Class));
		Body = &Spawner.SpawnActorAt<APlayerCharacter>(OutsideLocation, FRotator::ZeroRotator, {}, Class);
		ASC = Body->GetAbilitySystemComponent();
		ASSERT_THAT(IsNotNull(Body->GetHealthComponent()));
		ASSERT_THAT(IsNotNull(ASC));
		ASSERT_THAT(IsNotNull(ASC->GetSet<UZoneHealthSet>()));

		Hazard = &Spawner.SpawnActorAt<AZoneHazardVolume>(FVector::ZeroVector, FRotator::ZeroRotator);
		ASSERT_THAT(IsNotNull(Hazard));
		ASSERT_THAT(IsNotNull(Hazard->GetHazardBounds()));
		ASSERT_THAT(IsTrue(Hazard->IsHazardActive()));
		Spawner.GetWorld().GetWorldSettings()->NotifyBeginPlay();
		ASSERT_THAT(IsTrue(Hazard->HasActorBegunPlay()));
		ASSERT_THAT(IsTrue(Body->HasActorBegunPlay()));
	}

	void MoveBodyTo(const FVector& Location)
	{
		Body->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
		Hazard->GetHazardBounds()->UpdateOverlaps();
	}

	void TickWorld()
	{
		++GFrameCounter;
		Spawner.GetWorld().GetTimerManager().Tick(0.01f);
	}

	TEST_METHOD(EnteringAndExitingAppliesAndRemovesTagAndDamage)
	{
		ASSERT_THAT(IsFalse(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
		ASSERT_THAT(IsNear(100.f, Body->GetHealth(), Tolerance));

		MoveBodyTo(FVector::ZeroVector);
		TickWorld();
		ASSERT_THAT(IsTrue(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
		ASSERT_THAT(IsNear(95.f, Body->GetHealth(), Tolerance));

		const float HealthOnExit = Body->GetHealth();
		MoveBodyTo(OutsideLocation);
		ASSERT_THAT(IsFalse(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
		ASSERT_THAT(IsNear(HealthOnExit, Body->GetHealth(), Tolerance));
	}

	TEST_METHOD(ImmunityTagBlocksTagAndDamage)
	{
		ASC->AddLooseGameplayTag(ZoneGameplayTags::Immunity_Hazard_Radiation);

		MoveBodyTo(FVector::ZeroVector);
		ASSERT_THAT(IsFalse(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
		ASSERT_THAT(IsNear(100.f, Body->GetHealth(), Tolerance));
	}

	TEST_METHOD(DeactivationRemovesEffectAndReactivationReapplies)
	{
		MoveBodyTo(FVector::ZeroVector);
		TickWorld();
		ASSERT_THAT(IsTrue(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
		ASSERT_THAT(IsNear(95.f, Body->GetHealth(), Tolerance));

		Hazard->SetHazardActive(false);
		ASSERT_THAT(IsFalse(Hazard->IsHazardActive()));
		ASSERT_THAT(IsFalse(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));

		Hazard->SetHazardActive(true);
		TickWorld();
		ASSERT_THAT(IsTrue(Hazard->IsHazardActive()));
		ASSERT_THAT(IsTrue(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
		ASSERT_THAT(IsNear(90.f, Body->GetHealth(), Tolerance));
	}

	TEST_METHOD(DestroyingZoneRemovesEffectAndTag)
	{
		MoveBodyTo(FVector::ZeroVector);
		TickWorld();
		ASSERT_THAT(IsTrue(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
		ASSERT_THAT(IsNear(95.f, Body->GetHealth(), Tolerance));

		Hazard->Destroy();
		ASSERT_THAT(IsFalse(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
	}
};

#endif
