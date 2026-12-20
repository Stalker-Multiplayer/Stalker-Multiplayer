#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "AbilitySystemComponent.h"
#include "Components/ActorTestSpawner.h"
#include "Components/BoxComponent.h"
#include "Components/StateTreeAIComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "StalkerMP/GameModes/BaseGameState.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Hazards/ZoneHazardNavigation.h"
#include "StalkerMP/Hazards/ZoneHazardVolume.h"
#include "StalkerMP/Health/HealthComponent.h"
#include "StalkerMP/NPC/ZoneNPCCharacter.h"
#include "StalkerMP/NPC/ZoneNPCController.h"
#include "StalkerMP/NPC/ZoneShelterActor.h"
#include "StalkerMP/WorldEvents/ZoneBlowoutComponent.h"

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
		ASSERT_THAT(IsNear(5.f, NormalNPC.GetRadiation(), Tolerance));

		ASSERT_THAT(IsFalse(ImmuneASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
		ASSERT_THAT(IsNear(0.f, ImmuneNPC.GetRadiation(), Tolerance));
		ASSERT_THAT(IsNear(100.f, ImmuneNPC.GetHealth(), Tolerance));

		++GFrameCounter;
		Spawner.GetWorld().GetTimerManager().Tick(1.05f);
		ASSERT_THAT(IsTrue(NormalNPC.GetHealth() < 100.f));
		ASSERT_THAT(IsNear(100.f, ImmuneNPC.GetHealth(), Tolerance));
	}

	TEST_METHOD(PerceptionStateTreeAndHazardNavFilterAreConfigured)
	{
		AZoneNPCCharacter& NPC = Spawner.SpawnActorAt<AZoneNPCCharacter>(OutsideLocation, FRotator::ZeroRotator);
		Spawner.GetWorld().GetWorldSettings()->NotifyBeginPlay();

		AZoneNPCController* Controller = Cast<AZoneNPCController>(NPC.GetController());
		ASSERT_THAT(IsNotNull(Controller));
		ASSERT_THAT(IsNotNull(Controller->GetPerceptionComponent()));
		ASSERT_THAT(IsNotNull(Controller->GetStateTreeComponent()));
		ASSERT_THAT(AreEqual(UZoneHazardNavFilter::StaticClass(), Controller->GetDefaultNavigationFilterClass().Get()));

		const UZoneHazardNavArea* NavArea = GetDefault<UZoneHazardNavArea>();
		ASSERT_THAT(IsNotNull(NavArea));
		ASSERT_THAT(IsTrue(NavArea->DefaultCost > 1.f));
	}

	TEST_METHOD(ThreatTriggersReactionAndBlowoutOverridesToShelter)
	{
		ABaseGameState& GameState = Spawner.SpawnActorAt<ABaseGameState>(FVector::ZeroVector, FRotator::ZeroRotator);
		Spawner.GetWorld().SetGameState(&GameState);
		UZoneBlowoutComponent* Blowout = GameState.GetBlowoutComponent();
		ASSERT_THAT(IsNotNull(Blowout));

		AZoneShelterActor& Shelter = Spawner.SpawnActorAt<AZoneShelterActor>(FVector::ZeroVector, FRotator::ZeroRotator);
		AZoneNPCCharacter& NPC = Spawner.SpawnActorAt<AZoneNPCCharacter>(FVector(500.f, 0.f, 0.f), FRotator::ZeroRotator);
		Spawner.GetWorld().GetWorldSettings()->NotifyBeginPlay();

		AZoneNPCController* Controller = Cast<AZoneNPCController>(NPC.GetController());
		ASSERT_THAT(IsNotNull(Controller));
		ASSERT_THAT(AreEqual(EZoneNPCState::Roaming, Controller->GetNPCState()));
		ASSERT_THAT(IsFalse(Controller->HasActiveThreat()));

		// Hearing a gunshot or seeing a threat switches NPC into ReactingToThreat.
		Controller->ReportThreatStimulus(nullptr, FVector(900.f, 0.f, 0.f));
		ASSERT_THAT(IsTrue(Controller->HasActiveThreat()));
		ASSERT_THAT(AreEqual(EZoneNPCState::ReactingToThreat, Controller->GetNPCState()));

		// Blowout Warning has higher priority than threat and reserves a shelter slot.
		Blowout->TriggerBlowoutNow();
		ASSERT_THAT(IsTrue(Controller->IsBlowoutThreatActive()));
		ASSERT_THAT(AreEqual(&Shelter, Controller->GetReservedShelter()));
		ASSERT_THAT(IsTrue(
			Controller->GetNPCState() == EZoneNPCState::SeekingShelter
			|| Controller->GetNPCState() == EZoneNPCState::InShelter));
	}
};

#endif
