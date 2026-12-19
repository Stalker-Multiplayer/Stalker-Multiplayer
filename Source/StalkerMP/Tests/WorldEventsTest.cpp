#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Components/ActorTestSpawner.h"
#include "StalkerMP/GameModes/BaseGameState.h"
#include "StalkerMP/Hazards/ZoneHazardVolume.h"
#include "StalkerMP/WorldEvents/ZoneBlowoutComponent.h"
#include "StalkerMP/WorldEvents/ZoneBlowoutTypes.h"
#include "StalkerMP/WorldEvents/ZoneYardActor.h"

TEST_CLASS_WITH_FLAGS(ZoneWorldEvents, "StalkerMP.WorldEvents", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
{
	FActorTestSpawner Spawner;
	ABaseGameState* GameState = nullptr;
	UZoneBlowoutComponent* Blowout = nullptr;
	AZoneHazardVolume* VariantAHazard = nullptr;
	AZoneHazardVolume* VariantBHazard = nullptr;
	AZoneYardActor* Yard = nullptr;

	BEFORE_EACH()
	{
		GameState = &Spawner.SpawnActorAt<ABaseGameState>(FVector::ZeroVector, FRotator::ZeroRotator);
		ASSERT_THAT(IsNotNull(GameState));
		Spawner.GetWorld().SetGameState(GameState);

		Blowout = GameState->GetBlowoutComponent();
		ASSERT_THAT(IsNotNull(Blowout));

		VariantAHazard = &Spawner.SpawnActorAt<AZoneHazardVolume>(FVector::ZeroVector, FRotator::ZeroRotator);
		VariantBHazard = &Spawner.SpawnActorAt<AZoneHazardVolume>(FVector(500.f, 0.f, 0.f), FRotator::ZeroRotator);
		ASSERT_THAT(IsNotNull(VariantAHazard));
		ASSERT_THAT(IsNotNull(VariantBHazard));

		Yard = &Spawner.SpawnActorAt<AZoneYardActor>(FVector::ZeroVector, FRotator::ZeroRotator);
		ASSERT_THAT(IsNotNull(Yard));
		Yard->VariantAHazards.Add(VariantAHazard);
		Yard->VariantBHazards.Add(VariantBHazard);

		Spawner.GetWorld().GetWorldSettings()->NotifyBeginPlay();
		ASSERT_THAT(IsTrue(Yard->HasActorBegunPlay()));
		ASSERT_THAT(IsTrue(VariantAHazard->HasActorBegunPlay()));
		ASSERT_THAT(IsTrue(VariantBHazard->HasActorBegunPlay()));
	}

	TEST_METHOD(FullBlowoutCycleAdvancesPhasesAndBroadcastsDelegate)
	{
		TArray<FZoneBlowoutState> ObservedStates;
		const FDelegateHandle Handle = Blowout->OnPhaseChanged.AddLambda([&ObservedStates](const FZoneBlowoutState& State)
		{
			ObservedStates.Add(State);
		});

		ASSERT_THAT(AreEqual(EZoneBlowoutPhase::Calm, Blowout->GetCurrentPhase()));
		ASSERT_THAT(AreEqual(0, Blowout->GetEventNumber()));

		Blowout->AdvancePhaseNow();
		ASSERT_THAT(AreEqual(EZoneBlowoutPhase::Warning, Blowout->GetCurrentPhase()));
		ASSERT_THAT(AreEqual(1, Blowout->GetEventNumber()));

		Blowout->AdvancePhaseNow();
		ASSERT_THAT(AreEqual(EZoneBlowoutPhase::Active, Blowout->GetCurrentPhase()));
		ASSERT_THAT(AreEqual(1, Blowout->GetEventNumber()));

		Blowout->AdvancePhaseNow();
		ASSERT_THAT(AreEqual(EZoneBlowoutPhase::Aftermath, Blowout->GetCurrentPhase()));
		ASSERT_THAT(AreEqual(1, Blowout->GetEventNumber()));

		Blowout->AdvancePhaseNow();
		ASSERT_THAT(AreEqual(EZoneBlowoutPhase::Calm, Blowout->GetCurrentPhase()));
		ASSERT_THAT(AreEqual(1, Blowout->GetEventNumber()));

		Blowout->OnPhaseChanged.Remove(Handle);

		ASSERT_THAT(AreEqual(4, ObservedStates.Num()));
		ASSERT_THAT(AreEqual(EZoneBlowoutPhase::Warning, ObservedStates[0].Phase));
		ASSERT_THAT(AreEqual(1, ObservedStates[0].EventNumber));
		ASSERT_THAT(AreEqual(EZoneBlowoutPhase::Active, ObservedStates[1].Phase));
		ASSERT_THAT(AreEqual(EZoneBlowoutPhase::Aftermath, ObservedStates[2].Phase));
		ASSERT_THAT(AreEqual(EZoneBlowoutPhase::Calm, ObservedStates[3].Phase));
	}

	TEST_METHOD(YardSwitchesOncePerBlowoutAftermathAndTogglesBackOnNextEvent)
	{
		// Initially VariantA (0) is active, VariantB (1) is inactive.
		ASSERT_THAT(AreEqual(0, Yard->GetActiveVariantIndex()));
		ASSERT_THAT(IsTrue(VariantAHazard->IsHazardActive()));
		ASSERT_THAT(IsFalse(VariantBHazard->IsHazardActive()));

		// Event 1: Warning -> no switch
		Blowout->AdvancePhaseNow();
		ASSERT_THAT(AreEqual(EZoneBlowoutPhase::Warning, Blowout->GetCurrentPhase()));
		ASSERT_THAT(AreEqual(1, Blowout->GetEventNumber()));
		ASSERT_THAT(AreEqual(0, Yard->GetActiveVariantIndex()));
		ASSERT_THAT(IsTrue(VariantAHazard->IsHazardActive()));
		ASSERT_THAT(IsFalse(VariantBHazard->IsHazardActive()));

		// Event 1: Active -> no switch
		Blowout->AdvancePhaseNow();
		ASSERT_THAT(AreEqual(EZoneBlowoutPhase::Active, Blowout->GetCurrentPhase()));
		ASSERT_THAT(AreEqual(0, Yard->GetActiveVariantIndex()));
		ASSERT_THAT(IsTrue(VariantAHazard->IsHazardActive()));
		ASSERT_THAT(IsFalse(VariantBHazard->IsHazardActive()));

		// Event 1: Aftermath -> switch once to VariantB (1)
		Blowout->AdvancePhaseNow();
		ASSERT_THAT(AreEqual(EZoneBlowoutPhase::Aftermath, Blowout->GetCurrentPhase()));
		ASSERT_THAT(AreEqual(1, Yard->GetActiveVariantIndex()));
		ASSERT_THAT(IsFalse(VariantAHazard->IsHazardActive()));
		ASSERT_THAT(IsTrue(VariantBHazard->IsHazardActive()));

		// Duplicate Aftermath with the same EventNumber -> no second switch
		Blowout->OnPhaseChanged.Broadcast(Blowout->GetBlowoutState());
		ASSERT_THAT(AreEqual(1, Yard->GetActiveVariantIndex()));
		ASSERT_THAT(IsFalse(VariantAHazard->IsHazardActive()));
		ASSERT_THAT(IsTrue(VariantBHazard->IsHazardActive()));

		// Back to Calm -> stays on VariantB
		Blowout->AdvancePhaseNow();
		ASSERT_THAT(AreEqual(EZoneBlowoutPhase::Calm, Blowout->GetCurrentPhase()));
		ASSERT_THAT(AreEqual(1, Yard->GetActiveVariantIndex()));

		// Event 2: Warning -> Active -> Aftermath -> switch back to VariantA (0)
		Blowout->AdvancePhaseNow();
		ASSERT_THAT(AreEqual(2, Blowout->GetEventNumber()));
		ASSERT_THAT(AreEqual(1, Yard->GetActiveVariantIndex()));

		Blowout->AdvancePhaseNow();
		ASSERT_THAT(AreEqual(EZoneBlowoutPhase::Active, Blowout->GetCurrentPhase()));
		ASSERT_THAT(AreEqual(1, Yard->GetActiveVariantIndex()));

		Blowout->AdvancePhaseNow();
		ASSERT_THAT(AreEqual(EZoneBlowoutPhase::Aftermath, Blowout->GetCurrentPhase()));
		ASSERT_THAT(AreEqual(0, Yard->GetActiveVariantIndex()));
		ASSERT_THAT(IsTrue(VariantAHazard->IsHazardActive()));
		ASSERT_THAT(IsFalse(VariantBHazard->IsHazardActive()));
	}
};

#endif
