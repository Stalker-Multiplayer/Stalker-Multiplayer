#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "AbilitySystemComponent.h"
#include "Components/ActorTestSpawner.h"
#include "EngineUtils.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Hazards/ZoneBoltActor.h"
#include "StalkerMP/Health/HealthComponent.h"
#include "StalkerMP/Items/InventoryComponent.h"
#include "StalkerMP/Items/MedicineItem.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"

TEST_CLASS_WITH_FLAGS(PlayerAbilities, "StalkerMP.Abilities", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
{
	FActorTestSpawner Spawner;
	APlayerCharacter* Body = nullptr;
	UAbilitySystemComponent* ASC = nullptr;
	UInventoryComponent* Inventory = nullptr;
	static constexpr float Tolerance = 0.001f;

	BEFORE_EACH()
	{
		UClass* Class = LoadClass<APlayerCharacter>(nullptr,
			TEXT("/Game/Pawns/PlayerCharacter/PlayerCharacterBP.PlayerCharacterBP_C"));
		ASSERT_THAT(IsNotNull(Class));
		Body = &Spawner.SpawnActorAt<APlayerCharacter>(FVector::ZeroVector, FRotator::ZeroRotator, {}, Class);
		ASC = Body->GetAbilitySystemComponent();
		Inventory = Body->GetInventory();
		ASSERT_THAT(IsNotNull(Body->GetHealthComponent()));
		ASSERT_THAT(IsNotNull(ASC));
		ASSERT_THAT(IsNotNull(Inventory));

		Spawner.GetWorld().GetWorldSettings()->NotifyBeginPlay();
		ASSERT_THAT(IsTrue(Body->HasActorBegunPlay()));
	}

	AMedicineItem* SpawnAndPickupBandage()
	{
		UClass* BandageClass = LoadClass<AMedicineItem>(nullptr,
			TEXT("/Game/Items/Medicine/Bandage/BandageItem.BandageItem_C"));
		if (!BandageClass)
		{
			return nullptr;
		}
		AMedicineItem& Bandage = Spawner.SpawnActorAt<AMedicineItem>(
			Body->GetActorLocation() + FVector(100.f, 0.f, 0.f), FRotator::ZeroRotator, {}, BandageClass);
		Inventory->TryPickup(&Bandage);
		return &Bandage;
	}

	void TickWorld(float DeltaSeconds)
	{
		++GFrameCounter;
		Spawner.GetWorld().GetTimerManager().Tick(DeltaSeconds);
	}

	int32 CountBoltsInWorld()
	{
		int32 Count = 0;
		for (TActorIterator<AZoneBoltActor> It(&Spawner.GetWorld()); It; ++It)
		{
			if (IsValid(*It))
			{
				++Count;
			}
		}
		return Count;
	}

	TEST_METHOD(UseConsumableActivatesSetsStateAndCompletesAfterDelay)
	{
		Body->GetHealthComponent()->TryApplyDamage(20.f);
		ASSERT_THAT(IsNear(80.f, Body->GetHealth(), Tolerance));

		AMedicineItem* Bandage = SpawnAndPickupBandage();
		ASSERT_THAT(IsNotNull(Bandage));
		const int32 InitialStack = Bandage->GetStackSize();
		const float UseTime = Bandage->GetLongUseTime();
		ASSERT_THAT(IsTrue(UseTime > 0.f));

		Bandage->Server_Use();

		ASSERT_THAT(IsTrue(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_UsingItem)));
		ASSERT_THAT(IsTrue(Body->IsDoingLongAction()));
		ASSERT_THAT(IsNear(80.f, Body->GetHealth(), Tolerance));

		// First tick activates pending timers; second tick completes the WaitDelay.
		TickWorld(0.01f);
		TickWorld(UseTime + 0.1f);

		ASSERT_THAT(IsFalse(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_UsingItem)));
		ASSERT_THAT(IsFalse(Body->IsDoingLongAction()));
		ASSERT_THAT(IsNear(90.f, Body->GetHealth(), Tolerance));
		ASSERT_THAT(AreEqual(InitialStack - 1, Bandage->GetStackSize()));
	}

	TEST_METHOD(UseConsumableBlockedAndCancelledBySprintAndDeadTags)
	{
		Body->GetHealthComponent()->TryApplyDamage(20.f);
		AMedicineItem* Bandage = SpawnAndPickupBandage();
		ASSERT_THAT(IsNotNull(Bandage));
		const int32 InitialStack = Bandage->GetStackSize();
		const float UseTime = Bandage->GetLongUseTime();

		// Blocked while State.Sprinting is active.
		ASC->SetLooseGameplayTagCount(ZoneGameplayTags::State_Sprinting, 1);
		Bandage->Server_Use();
		ASSERT_THAT(IsFalse(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_UsingItem)));
		ASSERT_THAT(IsFalse(Body->IsDoingLongAction()));
		ASC->SetLooseGameplayTagCount(ZoneGameplayTags::State_Sprinting, 0);

		// Blocked while State.Dead is active.
		ASC->SetLooseGameplayTagCount(ZoneGameplayTags::State_Dead, 1);
		Bandage->Server_Use();
		ASSERT_THAT(IsFalse(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_UsingItem)));
		ASSERT_THAT(IsFalse(Body->IsDoingLongAction()));
		ASC->SetLooseGameplayTagCount(ZoneGameplayTags::State_Dead, 0);

		// Cancelled immediately when State.Sprinting is applied mid-use.
		Bandage->Server_Use();
		ASSERT_THAT(IsTrue(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_UsingItem)));
		ASSERT_THAT(IsTrue(Body->IsDoingLongAction()));

		ASC->SetLooseGameplayTagCount(ZoneGameplayTags::State_Sprinting, 1);
		ASSERT_THAT(IsFalse(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_UsingItem)));
		ASSERT_THAT(IsFalse(Body->IsDoingLongAction()));
		ASC->SetLooseGameplayTagCount(ZoneGameplayTags::State_Sprinting, 0);

		TickWorld(0.01f);
		TickWorld(UseTime + 0.1f);
		ASSERT_THAT(IsNear(80.f, Body->GetHealth(), Tolerance));
		ASSERT_THAT(AreEqual(InitialStack, Bandage->GetStackSize()));

		// Cancelled immediately when State.Dead is applied mid-use.
		Bandage->Server_Use();
		ASSERT_THAT(IsTrue(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_UsingItem)));
		ASSERT_THAT(IsTrue(Body->IsDoingLongAction()));

		ASC->SetLooseGameplayTagCount(ZoneGameplayTags::State_Dead, 1);
		ASSERT_THAT(IsFalse(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_UsingItem)));
		ASSERT_THAT(IsFalse(Body->IsDoingLongAction()));

		TickWorld(0.01f);
		TickWorld(UseTime + 0.1f);
		ASSERT_THAT(IsNear(80.f, Body->GetHealth(), Tolerance));
		ASSERT_THAT(AreEqual(InitialStack, Bandage->GetStackSize()));
	}

	TEST_METHOD(UseConsumableCancelsWhenItemDroppedMidUse)
	{
		Body->GetHealthComponent()->TryApplyDamage(20.f);
		AMedicineItem* Bandage = SpawnAndPickupBandage();
		ASSERT_THAT(IsNotNull(Bandage));
		const int32 InitialStack = Bandage->GetStackSize();
		const float UseTime = Bandage->GetLongUseTime();

		Bandage->Server_Use();
		ASSERT_THAT(IsTrue(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_UsingItem)));
		ASSERT_THAT(IsTrue(Body->IsDoingLongAction()));

		// Dropping increments InventoryRevision and removes ownership -> immediate cancel.
		Inventory->Server_DropItem(Bandage);
		ASSERT_THAT(IsFalse(ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_UsingItem)));
		ASSERT_THAT(IsFalse(Body->IsDoingLongAction()));

		TickWorld(0.01f);
		TickWorld(UseTime + 0.1f);
		ASSERT_THAT(IsNear(80.f, Body->GetHealth(), Tolerance));
		ASSERT_THAT(AreEqual(InitialStack, Bandage->GetStackSize()));
	}

	TEST_METHOD(ThrowBoltSpawnsActorAndIsBlockedWhileDeadOrUsingItem)
	{
		ASSERT_THAT(AreEqual(0, CountBoltsInWorld()));

		const auto TriggerThrowBolt = [this](float Strength)
		{
			FGameplayEventData EventData;
			EventData.EventTag = ZoneGameplayTags::Ability_ThrowBolt;
			EventData.Instigator = Body;
			EventData.Target = Body;
			EventData.EventMagnitude = Strength;
			return ASC->HandleGameplayEvent(ZoneGameplayTags::Ability_ThrowBolt, &EventData);
		};

		// Blocked while State.UsingItem is active.
		ASC->SetLooseGameplayTagCount(ZoneGameplayTags::State_UsingItem, 1);
		ASSERT_THAT(AreEqual(0, TriggerThrowBolt(1.0f)));
		ASSERT_THAT(AreEqual(0, CountBoltsInWorld()));
		ASC->SetLooseGameplayTagCount(ZoneGameplayTags::State_UsingItem, 0);

		// Blocked while State.Dead is active.
		ASC->SetLooseGameplayTagCount(ZoneGameplayTags::State_Dead, 1);
		ASSERT_THAT(AreEqual(0, TriggerThrowBolt(1.0f)));
		ASSERT_THAT(AreEqual(0, CountBoltsInWorld()));
		ASC->SetLooseGameplayTagCount(ZoneGameplayTags::State_Dead, 0);

		// Succeeds when alive and idle, spawning an AZoneBoltActor.
		ASSERT_THAT(AreEqual(1, TriggerThrowBolt(1.0f)));
		ASSERT_THAT(AreEqual(1, CountBoltsInWorld()));
	}
};

#endif
