#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "AbilitySystemComponent.h"
#include "Components/ActorTestSpawner.h"
#include "Components/BoxComponent.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Hazards/ZoneHazardVolume.h"
#include "StalkerMP/Health/HealthComponent.h"
#include "StalkerMP/NPC/ZoneNPCCharacter.h"
#include "StalkerMP/NPC/ZoneShelterActor.h"

TEST_CLASS_WITH_FLAGS(ZoneNPCTests, "StalkerMP.NPC", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
{
	FActorTestSpawner Spawner;
	static constexpr float Tolerance = 0.001f;
	static inline const FVector OutsideLocation = FVector(2000.f, 0.f, 0.f);

	void TickWorld()
	{
		++GFrameCounter;
		Spawner.GetWorld().GetTimerManager().Tick(0.01f);
	}

	TEST_METHOD(ShelterSlotContentionAndReleaseOnDeath)
	{
		AZoneShelterActor& Shelter = Spawner.SpawnActorAt<AZoneShelterActor>(FVector::ZeroVector, FRotator::ZeroRotator);
		AZoneNPCCharacter& NPC1 = Spawner.SpawnActorAt<AZoneNPCCharacter>(FVector(500.f, 0.f, 0.f), FRotator::ZeroRotator);
		AZoneNPCCharacter& NPC2 = Spawner.SpawnActorAt<AZoneNPCCharacter>(FVector(500.f, 200.f, 0.f), FRotator::ZeroRotator);
		AZoneNPCCharacter& NPC3 = Spawner.SpawnActorAt<AZoneNPCCharacter>(FVector(500.f, 400.f, 0.f), FRotator::ZeroRotator);

		Spawner.GetWorld().GetWorldSettings()->NotifyBeginPlay();

		ASSERT_THAT(AreEqual(2, Shelter.GetTotalSlotCount()));
		ASSERT_THAT(AreEqual(0, Shelter.GetOccupiedSlotCount()));

		int32 Slot1 = INDEX_NONE;
		int32 Slot2 = INDEX_NONE;
		int32 Slot3 = INDEX_NONE;
		FVector Loc1 = FVector::ZeroVector;
		FVector Loc2 = FVector::ZeroVector;
		FVector Loc3 = FVector::ZeroVector;

		ASSERT_THAT(IsTrue(Shelter.TryReserveSlot(&NPC1, Slot1, Loc1)));
		ASSERT_THAT(IsTrue(Shelter.TryReserveSlot(&NPC2, Slot2, Loc2)));
		ASSERT_THAT(AreNotEqual(Slot1, Slot2));
		ASSERT_THAT(AreEqual(2, Shelter.GetOccupiedSlotCount()));
		ASSERT_THAT(IsTrue(Shelter.HasReservedSlot(&NPC1)));
		ASSERT_THAT(IsTrue(Shelter.HasReservedSlot(&NPC2)));

		ASSERT_THAT(IsFalse(Shelter.TryReserveSlot(&NPC3, Slot3, Loc3)));
		ASSERT_THAT(IsFalse(Shelter.HasReservedSlot(&NPC3)));

		ASSERT_THAT(IsNotNull(NPC1.GetHealthComponent()));
		NPC1.GetHealthComponent()->TryApplyDamage(1000.f);
		ASSERT_THAT(IsTrue(NPC1.IsDead()));
		ASSERT_THAT(IsNear(0.f, NPC1.GetHealth(), Tolerance));
		ASSERT_THAT(IsFalse(Shelter.HasReservedSlot(&NPC1)));
		ASSERT_THAT(AreEqual(1, Shelter.GetOccupiedSlotCount()));

		ASSERT_THAT(IsTrue(Shelter.TryReserveSlot(&NPC3, Slot3, Loc3)));
		ASSERT_THAT(AreEqual(Slot1, Slot3));
		ASSERT_THAT(IsTrue(Shelter.HasReservedSlot(&NPC3)));
		ASSERT_THAT(AreEqual(2, Shelter.GetOccupiedSlotCount()));
	}

	TEST_METHOD(RadiationHazardDamagesNormalNPCAndRespectsImmunity)
	{
		AZoneHazardVolume& Hazard = Spawner.SpawnActorAt<AZoneHazardVolume>(FVector::ZeroVector, FRotator::ZeroRotator);
		AZoneNPCCharacter& NormalNPC = Spawner.SpawnActorAt<AZoneNPCCharacter>(OutsideLocation, FRotator::ZeroRotator);
		AZoneNPCCharacter& ImmuneNPC = Spawner.SpawnActorAt<AZoneNPCCharacter>(OutsideLocation + FVector(0.f, 200.f, 0.f), FRotator::ZeroRotator);

		Spawner.GetWorld().GetWorldSettings()->NotifyBeginPlay();

		UAbilitySystemComponent* NormalASC = NormalNPC.GetAbilitySystemComponent();
		UAbilitySystemComponent* ImmuneASC = ImmuneNPC.GetAbilitySystemComponent();
		ASSERT_THAT(IsNotNull(NormalASC));
		ASSERT_THAT(IsNotNull(ImmuneASC));

		ImmuneASC->AddLooseGameplayTag(ZoneGameplayTags::Immunity_Hazard_Radiation);

		NormalNPC.SetActorLocation(FVector::ZeroVector, false, nullptr, ETeleportType::TeleportPhysics);
		ImmuneNPC.SetActorLocation(FVector(0.f, 50.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		Hazard.GetHazardBounds()->UpdateOverlaps();
		TickWorld();

		ASSERT_THAT(IsTrue(NormalASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
		ASSERT_THAT(IsNear(95.f, NormalNPC.GetHealth(), Tolerance));

		ASSERT_THAT(IsFalse(ImmuneASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
		ASSERT_THAT(IsNear(100.f, ImmuneNPC.GetHealth(), Tolerance));
	}
};

#endif
