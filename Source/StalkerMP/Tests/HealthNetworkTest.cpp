#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Components/PIENetworkComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/NetConnection.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "StalkerMP/Health/HealthComponent.h"
#include "StalkerMP/Items/DeadBodyBackpack.h"
#include "StalkerMP/Items/InventoryComponent.h"
#include "StalkerMP/Items/MedicineItem.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"

NETWORK_TEST_CLASS(HealthReplication, "StalkerMP.Health")
{
	struct FState : FBasePIENetworkComponentState
	{
		TWeakObjectPtr<APlayerCharacter> Body;
	};

	FPIENetworkComponent<FState> Network{TestRunner, TestCommandBuilder, bInitializing};
	TWeakObjectPtr<AMedicineItem> Bandage;
	int32 CountBeforeUse = 0;

	BEFORE_EACH()
	{
		FNetworkComponentBuilder<FState>()
			.AsDedicatedServer()
			.WithClients(2)
			.WithGameInstanceClass(UGameInstance::StaticClass())
			.WithGameMode(AGameModeBase::StaticClass())
			.Build(Network);
	}

	TEST_METHOD(InterruptedHealingAndDeath)
	{
		Network
			.ThenServer([this](FState& Server)
			{
				UClass* Class = LoadClass<APlayerCharacter>(nullptr,
					TEXT("/Game/Pawns/PlayerCharacter/PlayerCharacterBP.PlayerCharacterBP_C"));
				ASSERT_THAT(IsNotNull(Class));
				APlayerCharacter* Body = Server.World->SpawnActor<APlayerCharacter>(Class, FVector(500, 0, 100), FRotator::ZeroRotator);
				ASSERT_THAT(IsNotNull(Body));
				Server.Body = Body;
				Body->GetCharacterMovement()->DisableMovement();
				Server.ClientConnections[0]->PlayerController->Possess(Body);
				Body->GetHealthComponent()->TryApplyDamage(5.f);
			})
			.UntilClients(TEXT("Both clients see the injured character"), [](FState& Client)
			{
				TActorIterator<APlayerCharacter> It(Client.World);
				if (!It) { return false; }
				Client.Body = *It;
				return Client.ClientIndex != 0 || (It->IsLocallyControlled() && FMath::IsNearlyEqual(It->GetHealth(), 95.f));
			})
			.ThenServer([this](FState& Server)
			{
				UClass* Class = LoadClass<AMedicineItem>(nullptr, TEXT("/Game/Items/Medicine/Bandage/BandageItem.BandageItem_C"));
				ASSERT_THAT(IsNotNull(Class));
				Bandage = Server.World->SpawnActor<AMedicineItem>(Class,
					Server.Body->GetActorLocation() + FVector(100, 0, 0), FRotator::ZeroRotator);
				ASSERT_THAT(IsNotNull(Bandage.Get()));
				UInventoryComponent* Inventory = Server.Body->FindComponentByClass<UInventoryComponent>();
				ASSERT_THAT(IsNotNull(Inventory));
				Inventory->Server_PickupItem(Bandage.Get());
				ASSERT_THAT(IsTrue(Bandage->GetOwner() == Server.Body.Get()));
				CountBeforeUse = Bandage->GetStackSize();
			})
			.UntilClient(TEXT("Inventory contains one usable item"), 0, [](FState& Owner)
			{
				if (!Owner.Body.IsValid()) { return false; }
				const auto* Inventory = Owner.Body->FindComponentByClass<UInventoryComponent>();
				return Inventory && Inventory->GetContents().GetItems().Num() == 1;
			})
			.ThenClient(1, [this](FState& Observer)
			{
				ASSERT_THAT(IsNotNull(Observer.Body.Get()));
				const auto* Inventory = Observer.Body->FindComponentByClass<UInventoryComponent>();
				ASSERT_THAT(IsNotNull(Inventory));
				ASSERT_THAT(IsTrue(Inventory->GetContents().GetItems().IsEmpty()));
			})
			.ThenServer([this](FState& Server)
			{
				ASSERT_THAT(IsNotNull(Bandage.Get()));
				Bandage->Server_Use();
				ASSERT_THAT(IsTrue(Server.Body->IsDoingLongAction()));
			})
			.UntilClients(TEXT("Both clients observe an active action"), [](FState& Client)
			{
				return Client.Body.IsValid() && Client.Body->IsDoingLongAction();
			})
			.ThenServer([this](FState& Server)
			{
				Server.ClientConnections[0]->PlayerController->UnPossess();
				ASSERT_THAT(IsFalse(Server.Body->IsDoingLongAction()));
				Server.Body->GetHealthComponent()->TryApplyDamage(1.f);
			})
			.UntilClient(TEXT("Owner lost control"), 0, [](FState& Client)
			{
				return Client.Body.IsValid() && !Client.Body->IsLocallyControlled();
			})
			.ThenServer([](FState& Server) { Server.ClientConnections[0]->PlayerController->Possess(Server.Body.Get()); })
			.UntilClient(TEXT("Same body, current HP"), 0, [](FState& Client)
			{
				return Client.Body.IsValid() && Client.Body->IsLocallyControlled()
					&& FMath::IsNearlyEqual(Client.Body->GetHealth(), 94.f)
					&& FMath::IsNearlyEqual(Client.Body->GetMaxHealth(), 100.f);
			})
			.ThenClient(1, [this](FState& Observer)
			{
				ASSERT_THAT(IsNotNull(Observer.Body.Get()));
				ASSERT_THAT(IsNear(0.f, Observer.Body->GetHealth(), 0.001f));
				ASSERT_THAT(IsNear(0.f, Observer.Body->GetMaxHealth(), 0.001f));
			})
			.ThenServer([this](FState& Server)
			{
				ASSERT_THAT(IsNear(94.f, Server.Body->GetHealth(), 0.001f));
				ASSERT_THAT(IsNotNull(Bandage.Get()));
				ASSERT_THAT(AreEqual(CountBeforeUse, Bandage->GetStackSize()));
				Server.Body->GetHealthComponent()->TryApplyDamage(100.f);
				Server.Body->GetHealthComponent()->TryApplyDamage(100.f);
				int32 Containers = 0;
				for (TActorIterator<ADeadBodyBackpack> It(Server.World); It; ++It) { ++Containers; }
				ASSERT_THAT(AreEqual(1, Containers));
			})
			.UntilClients(TEXT("Death is public"), [](FState& Client)
			{
				if (!Client.Body.IsValid() || !Client.Body->GetIsDead() || Client.Body->IsDoingLongAction())
				{
					return false;
				}
				TActorIterator<ADeadBodyBackpack> It(Client.World);
				if (!It || It->GetBackpackSize() == FIntPoint::ZeroValue) { return false; }
				const auto Items = It->GetContents().GetItems();
				return Items.Num() == 1 && Items[0]->GetOwner() == *It && !Items[0]->GetInventoryComponent();
			})
			.ThenServer([this](FState& Server)
			{
				auto* OldInventory = Server.Body->FindComponentByClass<UInventoryComponent>();
				ASSERT_THAT(IsTrue(OldInventory->GetContents().GetItems().IsEmpty()));
				ASSERT_THAT(IsNotNull(Bandage.Get()));
				auto* Container = Cast<ADeadBodyBackpack>(Bandage->GetOwner());
				ASSERT_THAT(IsNotNull(Container));
				ASSERT_THAT(IsTrue(Container->GetContents().Contains(Bandage.Get())));
				ASSERT_THAT(AreEqual(0, OldInventory->TryPickup(Bandage.Get())));

				APlayerCharacter* Other = Server.World->SpawnActor<APlayerCharacter>(Server.Body->GetClass(),
					Server.Body->GetActorLocation() + FVector(500, 0, 0), FRotator::ZeroRotator);
				ASSERT_THAT(IsNotNull(Other));
				Other->GetCharacterMovement()->DisableMovement();
				Server.ClientConnections[1]->PlayerController->Possess(Other);
				auto* Inventory = Other->FindComponentByClass<UInventoryComponent>();
				ASSERT_THAT(IsNotNull(Inventory));
				ASSERT_THAT(AreEqual(0, Inventory->TryPickup(Bandage.Get())));
				Other->SetActorLocation(Container->GetActorLocation() + FVector(150, 0, 100));
				ASSERT_THAT(AreEqual(CountBeforeUse, Inventory->TryPickup(Bandage.Get())));
				ASSERT_THAT(AreEqual(0, Inventory->TryPickup(Bandage.Get())));
				ASSERT_THAT(IsTrue(Container->GetContents().GetItems().IsEmpty()));
				Container->Destroy();
				Server.Body->Destroy();
				ASSERT_THAT(IsTrue(Inventory->OwnsItem(Bandage.Get())));
				ASSERT_THAT(AreEqual(CountBeforeUse, Bandage->GetStackSize()));
			})
			.UntilClient(TEXT("New owner keeps the stack after the container and old pawn disappear"), 1, [this](FState& Client)
			{
				auto* PC = Client.World->GetFirstPlayerController();
				auto* Body = PC ? Cast<APlayerCharacter>(PC->GetPawn()) : nullptr;
				if (!Body || !Body->IsLocallyControlled() || TActorIterator<ADeadBodyBackpack>(Client.World)) { return false; }
				const auto* Inventory = Body->FindComponentByClass<UInventoryComponent>();
				const auto Items = Inventory->GetContents().GetItems();
				auto* Stack = Items.Num() == 1 ? Cast<AMedicineItem>(Items[0]) : nullptr;
				return Stack && Stack->GetOwner() == Body && Stack->GetInventoryComponent() == Inventory
					&& Stack->GetStackSize() == CountBeforeUse;
			});
	}
};

#endif
