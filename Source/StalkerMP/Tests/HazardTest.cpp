#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "AbilitySystemComponent.h"
#include "Components/ActorTestSpawner.h"
#include "Components/BoxComponent.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Hazards/ZoneBoltActor.h"
#include "StalkerMP/Hazards/ZoneHazardEffects.h"
#include "StalkerMP/Hazards/ZoneHazardVolume.h"
#include "StalkerMP/Hazards/ZoneReactiveAnomaly.h"
#include "StalkerMP/Health/HealthComponent.h"
#include "StalkerMP/Health/ZoneHealthSet.h"
#include "StalkerMP/Items/ArmorItem.h"
#include "StalkerMP/Items/InventoryComponent.h"
#include "StalkerMP/NPC/ZoneNPCCharacter.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/WorldEvents/ZoneYardActor.h"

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

	void TickWorld(float DeltaSeconds = 0.01f)
	{
		++GFrameCounter;
		Spawner.GetWorld().GetTimerManager().Tick(DeltaSeconds);
	}

	TEST_METHOD(EnteringAndExitingAccumulatesRadiationDamagesAndDecays)
	{
		ASSERT_THAT(IsFalse(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
		ASSERT_THAT(IsNear(100.f, Body->GetHealth(), Tolerance));
		ASSERT_THAT(IsNear(0.f, Body->GetRadiation(), Tolerance));

		MoveBodyTo(FVector::ZeroVector);
		TickWorld();
		ASSERT_THAT(IsTrue(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
		ASSERT_THAT(IsNear(5.f, Body->GetRadiation(), Tolerance));
		ASSERT_THAT(IsNear(100.f, Body->GetHealth(), Tolerance));

		// Leaving the zone removes the active zone tag; sickness ticks damage and natural decay.
		MoveBodyTo(OutsideLocation);
		ASSERT_THAT(IsFalse(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));

		// Periodic GAS timers move from pending to active on the first tick, so advance slightly past 1.0s.
		TickWorld(1.05f);
		const float ExpectedHealth = 100.f - 5.f * UZoneRadiationSicknessExecution::DamagePerRadiationPoint;
		const float ExpectedRadiation = 5.f - UZoneRadiationSicknessExecution::NaturalDecayPerTick;
		ASSERT_THAT(IsNear(ExpectedHealth, Body->GetHealth(), Tolerance));
		ASSERT_THAT(IsNear(ExpectedRadiation, Body->GetRadiation(), Tolerance));
	}

	TEST_METHOD(ImmunityTagBlocksTagAndRadiation)
	{
		ASC->AddLooseGameplayTag(ZoneGameplayTags::Immunity_Hazard_Radiation);

		MoveBodyTo(FVector::ZeroVector);
		TickWorld();
		ASSERT_THAT(IsFalse(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
		ASSERT_THAT(IsNear(0.f, Body->GetRadiation(), Tolerance));
		ASSERT_THAT(IsNear(100.f, Body->GetHealth(), Tolerance));
	}

	TEST_METHOD(ArmorResistanceReducesRadiationAndUnequipRemovesProtectionInZone)
	{
		AArmorItem& Suit = Spawner.SpawnActorAt<AArmorItem>(OutsideLocation, FRotator::ZeroRotator);
		Suit.SetRadiationResistance(0.6f);

		UInventoryComponent* Inventory = Body->FindComponentByClass<UInventoryComponent>();
		ASSERT_THAT(IsNotNull(Inventory));
		ASSERT_THAT(AreEqual(1, Inventory->TryPickup(&Suit)));
		ASSERT_THAT(AreEqual(&Suit, Body->GetArmorItem()));
		ASSERT_THAT(IsNear(0.6f, Body->GetRadiationResistance(), Tolerance));

		MoveBodyTo(FVector::ZeroVector);
		TickWorld();
		ASSERT_THAT(IsNear(2.f, Body->GetRadiation(), Tolerance));

		// Dropping the suit inside the zone must remove its passive GE immediately before the next tick.
		Inventory->Server_DropItem(&Suit);
		ASSERT_THAT(IsNull(Body->GetArmorItem()));
		ASSERT_THAT(IsNear(0.f, Body->GetRadiationResistance(), Tolerance));

		TickWorld(1.05f);
		ASSERT_THAT(IsNear(7.f, Body->GetRadiation(), Tolerance));
	}

	TEST_METHOD(AntiradRemovesRadiationAndStopsSicknessDamage)
	{
		MoveBodyTo(FVector::ZeroVector);
		TickWorld();
		ASSERT_THAT(IsNear(5.f, Body->GetRadiation(), Tolerance));

		MoveBodyTo(OutsideLocation);
		const float Removed = Body->GetHealthComponent()->TryRemoveRadiation(50.f);
		ASSERT_THAT(IsNear(5.f, Removed, Tolerance));
		ASSERT_THAT(IsNear(0.f, Body->GetRadiation(), Tolerance));

		const float HealthAfterAntirad = Body->GetHealth();
		TickWorld(1.05f);
		ASSERT_THAT(IsNear(HealthAfterAntirad, Body->GetHealth(), Tolerance));
		ASSERT_THAT(IsNear(0.f, Body->GetRadiation(), Tolerance));
	}

	TEST_METHOD(DeactivationRemovesEffectAndReactivationReapplies)
	{
		MoveBodyTo(FVector::ZeroVector);
		TickWorld();
		ASSERT_THAT(IsTrue(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
		ASSERT_THAT(IsNear(5.f, Body->GetRadiation(), Tolerance));

		Hazard->SetHazardActive(false);
		ASSERT_THAT(IsFalse(Hazard->IsHazardActive()));
		ASSERT_THAT(IsFalse(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));

		Hazard->SetHazardActive(true);
		TickWorld();
		ASSERT_THAT(IsTrue(Hazard->IsHazardActive()));
		ASSERT_THAT(IsTrue(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
		ASSERT_THAT(IsNear(10.f, Body->GetRadiation(), Tolerance));
	}

	TEST_METHOD(DestroyingZoneRemovesEffectAndTag)
	{
		MoveBodyTo(FVector::ZeroVector);
		TickWorld();
		ASSERT_THAT(IsTrue(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
		ASSERT_THAT(IsNear(5.f, Body->GetRadiation(), Tolerance));

		Hazard->Destroy();
		ASSERT_THAT(IsFalse(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation)));
	}
};

TEST_CLASS_WITH_FLAGS(ReactiveAnomalies, "StalkerMP.Hazards", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
{
	FActorTestSpawner Spawner;
	APlayerCharacter* Body = nullptr;
	AZoneReactiveAnomaly* Anomaly = nullptr;
	static constexpr float Tolerance = 0.001f;
	static inline const FVector OutsideLocation = FVector(2000.f, 0.f, 0.f);

	BEFORE_EACH()
	{
		UClass* Class = LoadClass<APlayerCharacter>(nullptr,
			TEXT("/Game/Pawns/PlayerCharacter/PlayerCharacterBP.PlayerCharacterBP_C"));
		ASSERT_THAT(IsNotNull(Class));
		Body = &Spawner.SpawnActorAt<APlayerCharacter>(OutsideLocation, FRotator::ZeroRotator, {}, Class);

		Anomaly = &Spawner.SpawnActorAt<AZoneReactiveAnomaly>(FVector::ZeroVector, FRotator::ZeroRotator);
		ASSERT_THAT(IsNotNull(Anomaly));
		Anomaly->SetTriggerDelay(0.2f);
		Anomaly->SetCooldownDuration(3.0f);

		Spawner.GetWorld().GetWorldSettings()->NotifyBeginPlay();
		ASSERT_THAT(IsTrue(Anomaly->HasActorBegunPlay()));
		ASSERT_THAT(AreEqual(EZoneAnomalyState::Ready, Anomaly->GetAnomalyState()));
	}

	void TickWorld(float DeltaSeconds = 0.01f)
	{
		++GFrameCounter;
		Spawner.GetWorld().GetTimerManager().Tick(DeltaSeconds);
	}

	TEST_METHOD(BoltDischargesAnomalyAndOpensSafePassageWindow)
	{
		AZoneBoltActor& Bolt = Spawner.SpawnActorAt<AZoneBoltActor>(FVector::ZeroVector, FRotator::ZeroRotator);
		Anomaly->GetHazardBounds()->UpdateOverlaps();
		ASSERT_THAT(AreEqual(EZoneAnomalyState::Triggered, Anomaly->GetAnomalyState()));

		// Advance past TriggerDelay so the anomaly discharges and enters Cooldown.
		TickWorld(0.01f);
		TickWorld(0.25f);
		ASSERT_THAT(AreEqual(EZoneAnomalyState::Cooldown, Anomaly->GetAnomalyState()));

		// Move bolt out and walk player through during the safe cooldown window.
		Bolt.SetActorLocation(OutsideLocation, false, nullptr, ETeleportType::TeleportPhysics);
		Body->SetActorLocation(FVector::ZeroVector, false, nullptr, ETeleportType::TeleportPhysics);
		Anomaly->GetHazardBounds()->UpdateOverlaps();
		ASSERT_THAT(AreEqual(EZoneAnomalyState::Cooldown, Anomaly->GetAnomalyState()));
		ASSERT_THAT(IsNear(100.f, Body->GetHealth(), Tolerance));

		// Exit and wait out CooldownDuration -> returns to Ready.
		Body->SetActorLocation(OutsideLocation, false, nullptr, ETeleportType::TeleportPhysics);
		Anomaly->GetHazardBounds()->UpdateOverlaps();
		TickWorld(0.01f);
		TickWorld(3.05f);
		ASSERT_THAT(AreEqual(EZoneAnomalyState::Ready, Anomaly->GetAnomalyState()));
	}

	TEST_METHOD(NPCInsideAnomalyTakesGASDamageAndRespectsElectroImmunity)
	{
		AZoneNPCCharacter& NormalNPC = Spawner.SpawnActorAt<AZoneNPCCharacter>(OutsideLocation, FRotator::ZeroRotator);
		AZoneNPCCharacter& ImmuneNPC = Spawner.SpawnActorAt<AZoneNPCCharacter>(OutsideLocation + FVector(0.f, 200.f, 0.f), FRotator::ZeroRotator);
		NormalNPC.DispatchBeginPlay();
		ImmuneNPC.DispatchBeginPlay();

		UAbilitySystemComponent* ImmuneASC = ImmuneNPC.GetAbilitySystemComponent();
		ASSERT_THAT(IsNotNull(ImmuneASC));
		ImmuneASC->AddLooseGameplayTag(ZoneGameplayTags::Immunity_Hazard_Electro);

		NormalNPC.SetActorLocation(FVector::ZeroVector, false, nullptr, ETeleportType::TeleportPhysics);
		ImmuneNPC.SetActorLocation(FVector(0.f, 40.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		Anomaly->GetHazardBounds()->UpdateOverlaps();
		ASSERT_THAT(AreEqual(EZoneAnomalyState::Triggered, Anomaly->GetAnomalyState()));

		TickWorld(0.01f);
		TickWorld(0.25f);
		ASSERT_THAT(AreEqual(EZoneAnomalyState::Cooldown, Anomaly->GetAnomalyState()));
		ASSERT_THAT(IsNear(65.f, NormalNPC.GetHealth(), Tolerance));
		ASSERT_THAT(IsNear(100.f, ImmuneNPC.GetHealth(), Tolerance));
	}

	TEST_METHOD(YardTogglesReactiveAnomalyLikeAnyHazardVolume)
	{
		AZoneYardActor& Yard = Spawner.SpawnActorAt<AZoneYardActor>(OutsideLocation, FRotator::ZeroRotator);
		Yard.VariantAHazards.Add(Anomaly);
		Yard.DispatchBeginPlay();

		ASSERT_THAT(IsTrue(Anomaly->IsHazardActive()));

		Yard.SetActiveVariant(1);
		ASSERT_THAT(IsFalse(Anomaly->IsHazardActive()));
		ASSERT_THAT(AreEqual(EZoneAnomalyState::Ready, Anomaly->GetAnomalyState()));

		// Inactive anomaly must ignore actors entering its bounds.
		AZoneBoltActor& Bolt = Spawner.SpawnActorAt<AZoneBoltActor>(FVector::ZeroVector, FRotator::ZeroRotator);
		Anomaly->GetHazardBounds()->UpdateOverlaps();
		ASSERT_THAT(AreEqual(EZoneAnomalyState::Ready, Anomaly->GetAnomalyState()));

		// Re-activating via Yard triggers on the already-overlapping bolt.
		Yard.SetActiveVariant(0);
		ASSERT_THAT(IsTrue(Anomaly->IsHazardActive()));
		ASSERT_THAT(AreEqual(EZoneAnomalyState::Triggered, Anomaly->GetAnomalyState()));
		Bolt.Destroy();
	}
};

#endif
