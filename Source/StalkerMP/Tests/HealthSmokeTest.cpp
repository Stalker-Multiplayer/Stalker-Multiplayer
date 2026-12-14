#include "HealthSmokeTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "StalkerMP/StalkerMP.h"
#include "StalkerMP/GameModes/BaseGameMode.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/Health/HealthComponent.h"
#include "StalkerMP/Health/ZoneHealthSet.h"
#include "StalkerMP/Items/DeadBodyBackpack.h"
#include "StalkerMP/Items/InventoryComponent.h"
#include "StalkerMP/Items/MedicineItem.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "AbilitySystemComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

namespace HealthSmokeTest
{
	static AMedicineItem* GiveMedicine(APlayerCharacter& Body, const TCHAR* Path)
	{
		UClass* Class = LoadClass<AMedicineItem>(nullptr, Path);
		UInventoryComponent* Inventory = Body.FindComponentByClass<UInventoryComponent>();
		if (!Class || !Inventory)
		{
			return nullptr;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AMedicineItem* Item = Body.GetWorld()->SpawnActor<AMedicineItem>(Class, Body.GetActorTransform(), Params);
		if (Item)
		{
			Inventory->Server_PickupItem(Item);
		}
		return IsValid(Item) && Item->GetOwner() == &Body ? Item : nullptr;
	}

	enum class ECheck { Bandage, Unpossessed, Repossessed, Equipped, Interrupted, Transfer, AlreadyFull, Kit, Death };

	struct FScenario
	{
		TWeakObjectPtr<ABasePlayerController> Player;
		TWeakObjectPtr<APlayerCharacter> Target;
		TWeakObjectPtr<UAbilitySystemComponent> AbilitySystem;
		TWeakObjectPtr<const UZoneHealthSet> HealthSet;
		TWeakObjectPtr<AMedicineItem> Bandage;
		TWeakObjectPtr<AMedicineItem> Kit;

		bool HasOriginalHealth(APlayerCharacter& Body) const
		{
			TArray<UAbilitySystemComponent*> Systems;
			Body.GetComponents(Systems);
			if (Systems.Num() != 1 || !AbilitySystem.IsValid() || Systems[0] != AbilitySystem.Get()
				|| !HealthSet.IsValid() || AbilitySystem->GetSet<UZoneHealthSet>() != HealthSet.Get())
			{
				return false;
			}
			int32 Count = 0;
			for (const UAttributeSet* Set : AbilitySystem->GetSpawnedAttributes())
			{
				if (IsValid(Set) && Set->IsA<UZoneHealthSet>()) { ++Count; }
			}
			return Count == 1;
		}

		// The shipped consumables take 2.5 and 2.8 seconds. Let their real server timers finish.
		void Schedule(ECheck Step, float Delay = 3.25f) const
		{
			FTimerHandle Timer;
			Player->GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(Player.Get(),
				[Scenario = *this, Step]() mutable { Scenario.CheckStep(Step); }), Delay, false);
		}

		void CheckStep(ECheck Step)
		{
			APlayerCharacter* Body = Target.Get();
			if (!Body || !Bandage.IsValid() || !IsValid(Bandage->GetInventoryComponent()))
			{
				UE_LOG(LogStalkerPlayer, Error, TEXT("Health test lost body or bandage at step=%d"), static_cast<int32>(Step));
				return;
			}
			auto Expect = [this, Body](float HP, int32 Count)
			{
				return Bandage->GetStackSize() == Count && !Body->IsDoingLongAction()
					&& FMath::IsNearlyEqual(Body->GetHealth(), HP, 0.001f);
			};

			UHealthComponent* Health = Body->GetHealthComponent();
			UInventoryComponent* Inventory = Bandage->GetInventoryComponent();
			switch (Step)
			{
			case ECheck::Bandage:
				if (!Expect(100.f, 2)) { break; }
				Bandage->Server_Use();
				if (!Expect(100.f, 2)) { break; } // Cannot start at full HP.
				Health->TryApplyDamage(5.f);
				Bandage->Server_Use();
				if (!Body->IsDoingLongAction()) { break; }
				Player->UnPossess();
				Player->SetViewTarget(Body);
				// Replicate the gap in ownership instead of collapsing both changes into a single frame.
				Schedule(ECheck::Unpossessed, 1.f);
				return;
			case ECheck::Unpossessed:
				if (Player->GetPawn() || Body->GetController() || !Expect(95.f, 2)) { break; }
				Health->TryApplyDamage(1.f);
				Player->Possess(Body);
				if (Player->GetPawn() != Body || !Expect(94.f, 2)) { break; }
				Schedule(ECheck::Repossessed);
				return;
			case ECheck::Repossessed:
				if (!HasOriginalHealth(*Body) || !Expect(94.f, 2) || !Inventory->GetWeapon3()) { break; }
				Body->Heal(1);
				Body->TakeDamage(0.2f, FDamageEvent(), nullptr, nullptr);
				if (!Expect(94.f, 2)) { break; } // The old adapter must still run exactly once.
				Inventory->Server_UseWeapon(Inventory->GetWeapon3());
				Schedule(ECheck::Equipped, 1.f);
				return;
			case ECheck::Equipped:
				if (!Body->GetWeaponItem() || !Expect(94.f, 2)) { break; }
				Bandage->Server_Use();
				if (Body->IsDoingLongAction() || Body->GetWeaponHoldState() != EWeaponHoldState::Hiding) { break; }
				// Replacing the active slot interrupts the pending animation notify.
				Inventory->Server_UseWeapon(nullptr);
				Schedule(ECheck::Interrupted, 1.f);
				return;
			case ECheck::Interrupted:
				if (Body->GetWeaponItem() || !Expect(94.f, 2)) { break; }
				Bandage->Server_Use();
				if (!Body->IsDoingLongAction()) { break; }
				Inventory->Server_DropItem(Bandage.Get());
				if (Bandage->GetOwner() || Body->IsDoingLongAction()) { break; }
				Inventory->Server_PickupItem(Bandage.Get());
				if (Bandage->GetOwner() != Body) { break; }
				Schedule(ECheck::Transfer);
				return;
			case ECheck::Transfer:
				if (!Expect(94.f, 2)) { break; }
				Bandage->Server_Use();
				if (!Body->IsDoingLongAction()) { break; }
				Body->Heal(6);
				Schedule(ECheck::AlreadyFull);
				return;
			case ECheck::AlreadyFull:
				if (!Expect(100.f, 1)) { break; }
				Health->TryApplyDamage(60.f);
				Kit = GiveMedicine(*Body, TEXT("/Game/Items/Medicine/FirstAidKit/FirstAidKitItem.FirstAidKitItem_C"));
				if (!Kit.IsValid() || Kit->GetStackSize() != 1) { break; }
				Kit->Server_Use();
				if (!Body->IsDoingLongAction()) { break; }
				Schedule(ECheck::Kit);
				return;
			case ECheck::Kit:
				if (Kit.IsValid() || !Expect(90.f, 1)) { break; }
				Bandage->Server_Use();
				if (!Body->IsDoingLongAction()) { break; }
				Health->TryApplyDamage(100.f);
				Health->TryApplyDamage(100.f);
				Health->TryHeal(10.f);
				Schedule(ECheck::Death);
				return;
			case ECheck::Death:
			{
				if (!Expect(0.f, 1)) { break; }
				int32 Containers = 0;
				for (TActorIterator<ADeadBodyBackpack> It(Body->GetWorld()); It; ++It)
				{
					TArray<ABaseItem*> Items;
					It->GetAllItems(Items);
					if (Items.Contains(Bandage.Get())) { ++Containers; }
				}
				ABaseGameMode* Mode = Body->GetWorld()->GetAuthGameMode<ABaseGameMode>();
				if (!Mode || !Body->GetIsDead() || Containers != 1) { break; }
				// Use the same replacement path as Dev Tools. A different body starts with its own full set.
				APlayerCharacter* Next = Cast<APlayerCharacter>(Mode->RespawnAsPawn(
					Player.Get(), Body->GetClass(), Body->GetActorTransform(), true, true));
				if (!Next || Next == Body || Next->GetHealth() != 100.f || Player->GetPawn() != Next)
				{
					UE_LOG(LogStalkerPlayer, Error, TEXT("Health test failed to replace the dead body"));
					return;
				}
				Next->GetCharacterMovement()->DisableMovement();
				Next->GetHealthComponent()->TryApplyDamage(2.75f);
				UE_LOG(LogStalkerPlayer, Log, TEXT("Health test passed: medicine, repossession, transfer, death, replacement"));
				return;
			}
			}
			UE_LOG(LogStalkerPlayer, Error, TEXT("Health test failed step=%d hp=%g count=%d active=%d"),
				static_cast<int32>(Step), Body->GetHealth(), Bandage->GetStackSize(), Body->IsDoingLongAction() ? 1 : 0);
		}
	};

	void OnPlayerEntered(APlayerController& Player, int32 PlayerCount)
	{
		if (!FParse::Param(FCommandLine::Get(), TEXT("TestZoneHealth")) || Player.GetNetMode() != NM_DedicatedServer
			|| Player.GetPlayerNetworkAddress() != TEXT("127.0.0.1"))
		{
			return;
		}

		APlayerCharacter* Body = CastChecked<APlayerCharacter>(Player.GetPawn());
		Body->GetCharacterMovement()->DisableMovement();
		if (PlayerCount == 1)
		{
			// LocalServer waits for this owner's replicated value before connecting the observer.
			for (int32 Index = 0; Index < 10; ++Index)
			{
				Body->GetHealthComponent()->TryApplyDamage(0.2f);
			}
			return;
		}

		for (FConstPlayerControllerIterator It = Player.GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* Other = It->Get();
			if (!Other || Other == &Player || Other->GetPlayerNetworkAddress() != TEXT("127.0.0.1")) { continue; }
			APlayerCharacter* First = Cast<APlayerCharacter>(Other->GetPawn());
			if (PlayerCount != 2 || !First || !FMath::IsNearlyEqual(First->GetHealth(), 98.f, 0.001f)) { break; }

			// Both bodies must be relevant. Different values make cross-owner replication visible in the logs.
			Body->SetActorLocation(First->GetActorLocation() + FVector(200, 0, 0));
			Body->TakeDamage(0.2f, FDamageEvent(), nullptr, nullptr);
			Body->GetHealthComponent()->TryApplyDamage(2.5f);
			if (Body->GetHealth() != 96.5f) { break; }

			First->GetHealthComponent()->TryApplyDamage(3.f);
			AMedicineItem* Bandage = GiveMedicine(*First, TEXT("/Game/Items/Medicine/Bandage/BandageItem.BandageItem_C"));
			FScenario Scenario;
			Scenario.Player = Cast<ABasePlayerController>(Other);
			Scenario.Target = First;
			Scenario.AbilitySystem = First->GetAbilitySystemComponent();
			if (!Scenario.AbilitySystem.IsValid()) { break; }
			Scenario.HealthSet = Scenario.AbilitySystem->GetSet<UZoneHealthSet>();
			Scenario.Bandage = Bandage;
			if (!Scenario.Player.IsValid() || !Scenario.HasOriginalHealth(*First)
				|| !Bandage || Bandage->GetStackSize() != 3) { break; }
			Bandage->Server_Use();
			if (!First->IsDoingLongAction()) { break; }
			Scenario.Schedule(ECheck::Bandage);
			return;
		}
		UE_LOG(LogStalkerPlayer, Error, TEXT("Health test failed during setup"));
	}
}

#endif
