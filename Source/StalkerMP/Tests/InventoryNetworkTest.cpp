#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Components/PIENetworkComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/NetConnection.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "StalkerMP/Health/HealthComponent.h"
#include "StalkerMP/Items/BaseWeaponItem.h"
#include "StalkerMP/Items/InventoryComponent.h"
#include "StalkerMP/Items/MedicineItem.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/Pawns/PlayerCharacter/StalkerCharacterMovementComponent.h"

NETWORK_TEST_CLASS(InventoryReplication, "StalkerMP.Items")
{
	struct FState : FBasePIENetworkComponentState
	{
		TWeakObjectPtr<APlayerCharacter> Body;
		TWeakObjectPtr<AMedicineItem> Bandage;
		int32 ContentsChangedCount = 0;
	};

	FPIENetworkComponent<FState> Network{TestRunner, TestCommandBuilder, bInitializing};

	BEFORE_EACH()
	{
		FNetworkComponentBuilder<FState>()
			.AsDedicatedServer()
			.WithClients(2)
			.WithGameInstanceClass(UGameInstance::StaticClass())
			.WithGameMode(AGameModeBase::StaticClass())
			.Build(Network);
	}

	static APlayerCharacter* SpawnBody(FState& Server, int32 Index, UClass* BodyClass)
	{
		if (!BodyClass) { return nullptr; }
		APlayerCharacter* Body = Server.World->SpawnActor<APlayerCharacter>(BodyClass,
			FVector(400 + 200 * Index, 0, 100), FRotator::ZeroRotator);
		if (Body)
		{
			Body->GetCharacterMovement()->DisableMovement();
			Server.ClientConnections[Index]->PlayerController->Possess(Body);
		}
		return Body;
	}

	static AMedicineItem* SpawnBandage(FState& Server)
	{
		UClass* Class = LoadClass<AMedicineItem>(nullptr, TEXT("/Game/Items/Medicine/Bandage/BandageItem.BandageItem_C"));
		return Class ? Server.World->SpawnActor<AMedicineItem>(Class, FVector(500, 0, 100), FRotator::ZeroRotator) : nullptr;
	}

	static void RequestPickup(FState& Client)
	{
		Client.Body->FindComponentByClass<UInventoryComponent>()->Server_PickupItem(Client.Bandage.Get());
	}

	TEST_METHOD(TwoClientsRequestTheSameItem)
	{
		Network
			.ThenServer([this](FState& Server)
			{
				UClass* Class = LoadClass<APlayerCharacter>(nullptr,
					TEXT("/Game/Pawns/PlayerCharacter/PlayerCharacterBP.PlayerCharacterBP_C"));
				ASSERT_THAT(IsNotNull(SpawnBody(Server, 0, Class)));
				ASSERT_THAT(IsNotNull(SpawnBody(Server, 1, Class)));
				Server.Bandage = SpawnBandage(Server);
				ASSERT_THAT(IsNotNull(Server.Bandage.Get()));
			})
			.UntilClients(TEXT("Both clients can see the same loose item"), [](FState& Client)
			{
				auto* PC = Client.World->GetFirstPlayerController();
				TActorIterator<AMedicineItem> It(Client.World);
				if (!PC || !It || !It->GetCanBePickedUp()) { return false; }
				Client.Body = Cast<APlayerCharacter>(PC->GetPawn());
				Client.Bandage = *It;
				return Client.Body.IsValid() && Client.Body->IsLocallyControlled();
			})
			.ThenClient(0, [](FState& Client) { RequestPickup(Client); })
			.ThenClient(1, [](FState& Client) { RequestPickup(Client); })
			.UntilClients(TEXT("One owner and a matching owner-only inventory"), [](FState& Client)
			{
				if (!Client.Body.IsValid() || !Client.Bandage.IsValid() || !Client.Bandage->GetOwner()
					|| Client.Bandage->GetCanBePickedUp()) { return false; }
				auto* Inventory = Client.Body->FindComponentByClass<UInventoryComponent>();
				return Inventory->GetContents().Contains(Client.Bandage.Get()) == (Client.Bandage->GetOwner() == Client.Body.Get());
			})
			.ThenServer([this](FState& Server)
			{
				ASSERT_THAT(IsNotNull(Server.Bandage.Get()));
				int32 Owners = 0;
				for (TActorIterator<APlayerCharacter> It(Server.World); It; ++It)
				{
					auto* Inventory = It->FindComponentByClass<UInventoryComponent>();
					if (Inventory->GetContents().Contains(Server.Bandage.Get()))
					{
						ASSERT_THAT(IsTrue(Inventory->OwnsItem(Server.Bandage.Get())));
						++Owners;
					}
					else
					{
						ASSERT_THAT(AreEqual(0, Inventory->TryPickup(Server.Bandage.Get())));
					}
				}
				ASSERT_THAT(AreEqual(1, Owners));
				ASSERT_THAT(AreEqual(3, Server.Bandage->GetStackSize()));
			});
	}

	TEST_METHOD(PartialStackKeepsRemainderInWorld)
	{
		Network.ThenServer([this](FState& Server)
		{
			// Native body has a one-cell backpack.
			auto* Body = SpawnBody(Server, 0, APlayerCharacter::StaticClass());
			ASSERT_THAT(IsNotNull(Body));
			auto* Inventory = Body->FindComponentByClass<UInventoryComponent>();
			ASSERT_THAT(IsTrue(Inventory->GetBackpackSize() == FIntPoint(1, 1)));
			auto* Packed = SpawnBandage(Server);
			auto* Loose = SpawnBandage(Server);
			ASSERT_THAT(IsNotNull(Packed));
			ASSERT_THAT(IsNotNull(Loose));
			Packed->AddToStack(Packed->GetFreeStackSize() - 1);
			ASSERT_THAT(AreEqual(Packed->GetMaxStackSize() - 1, Inventory->TryPickup(Packed)));
			const int32 Total = Packed->GetStackSize() + Loose->GetStackSize();
			ASSERT_THAT(AreEqual(1, Inventory->TryPickup(Loose)));
			ASSERT_THAT(AreEqual(0, Inventory->TryPickup(Loose)));
			ASSERT_THAT(AreEqual(Total, Packed->GetStackSize() + Loose->GetStackSize()));
			ASSERT_THAT(IsTrue(!Loose->GetOwner() && Loose->GetCanBePickedUp()));
			ASSERT_THAT(IsTrue(Inventory->OwnsItem(Packed)));
			Inventory->Server_MoveItem(Packed, ESlotType::ST_None, FIntPoint(MAX_int32, -1));
			ASSERT_THAT(IsTrue(Inventory->GetContents().At(FIntPoint::ZeroValue) == Packed));
			Packed->Destroy();
			ASSERT_THAT(IsTrue(Inventory->GetContents().Backpack.IsEmpty()));
			ASSERT_THAT(AreEqual(2, Inventory->TryPickup(Loose)));
		});
	}

	TEST_METHOD(HeldSprintCannotCancelANewUse)
	{
		Network.ThenServer([this](FState& Server)
		{
			auto* Body = SpawnBody(Server, 0, LoadClass<APlayerCharacter>(nullptr,
				TEXT("/Game/Pawns/PlayerCharacter/PlayerCharacterBP.PlayerCharacterBP_C")));
			ASSERT_THAT(IsNotNull(Body));
			auto* Movement = Cast<UStalkerCharacterMovementComponent>(Body->GetCharacterMovement());
			ASSERT_THAT(IsNotNull(Movement));
			Body->GetHealthComponent()->TryApplyDamage(20.f);
			auto* Bandage = SpawnBandage(Server);
			ASSERT_THAT(IsNotNull(Bandage));
			ASSERT_THAT(AreEqual(3, Body->GetInventory()->TryPickup(Bandage)));

			// Inject moves in one frame so the client's next update cannot race this sequence.
			constexpr uint8 Forward = FSavedMove_Character::FLAG_Custom_2;
			constexpr uint8 Sprint = FSavedMove_Character::FLAG_Custom_1;
			Movement->Velocity = FVector(700, 0, 0);
			Movement->UpdateFromCompressedFlags(Forward | Sprint);
			ASSERT_THAT(IsTrue(Body->GetMovingMode() == EMovingMode::Sprinting));
			Bandage->Server_Use();
			ASSERT_THAT(IsTrue(Body->IsDoingLongAction()));

			// Moves sent before Client_StopSprint reached the owner must not restore sprint.
			Movement->UpdateFromCompressedFlags(Forward | Sprint);
			Movement->UpdateFromCompressedFlags(Forward | Sprint);
			ASSERT_THAT(IsTrue(Body->GetMovingMode() == EMovingMode::Walking));
			ASSERT_THAT(IsTrue((Movement->GetRequestedFlags() & Sprint) == 0));

			Movement->UpdateFromCompressedFlags(Forward);
			Movement->UpdateFromCompressedFlags(Forward | Sprint);
			ASSERT_THAT(IsTrue(Body->GetMovingMode() == EMovingMode::Sprinting));
			ASSERT_THAT(IsTrue((Movement->GetRequestedFlags() & Sprint) != 0));
		});
	}

	TEST_METHOD(InterruptedUseWithNoServerAnimation)
	{
		Network
			.ThenServer([this](FState& Server)
			{
				Server.Body = SpawnBody(Server, 0, LoadClass<APlayerCharacter>(nullptr,
					TEXT("/Game/Pawns/PlayerCharacter/PlayerCharacterBP.PlayerCharacterBP_C")));
				ASSERT_THAT(IsNotNull(Server.Body.Get()));
				TArray<USkeletalMeshComponent*> Meshes;
				Server.Body->GetComponents(Meshes);
				for (auto* Mesh : Meshes) { Mesh->SetComponentTickEnabled(false); }
				Server.Body->GetHealthComponent()->TryApplyDamage(20.f);
				auto* Inventory = Server.Body->FindComponentByClass<UInventoryComponent>();
				ASSERT_THAT(IsNotNull(Inventory->GetWeapon3()));
				Inventory->SelectWeapon(Inventory->GetWeapon3());
				Server.Bandage = SpawnBandage(Server);
				ASSERT_THAT(IsNotNull(Server.Bandage.Get()));
				ASSERT_THAT(AreEqual(3, Inventory->TryPickup(Server.Bandage.Get())));
				Server.Bandage->Server_Use();
				ASSERT_THAT(IsTrue(Server.Body->GetWeaponHoldState() == EWeaponHoldState::Hiding));
				// Changing selection while waiting cancels the queued start.
				Inventory->SelectWeapon(nullptr);
				ASSERT_THAT(IsFalse(Server.Body->IsDoingLongAction()));
				Inventory->SelectWeapon(Inventory->GetWeapon3());
				Server.Bandage->Server_Use();
			})
			.UntilClients(TEXT("The server starts use without an animation notify"), [](FState& Client)
			{
				TActorIterator<APlayerCharacter> It(Client.World);
				return It && It->IsDoingLongAction();
			})
			.ThenServer([this](FState& Server)
			{
				auto* Inventory = Server.Body->FindComponentByClass<UInventoryComponent>();
				Inventory->Server_DropItem(Server.Bandage.Get());
				ASSERT_THAT(IsFalse(Server.Body->IsDoingLongAction()));
				ASSERT_THAT(AreEqual(3, Inventory->TryPickup(Server.Bandage.Get())));
				ASSERT_THAT(IsTrue(Server.Body->GetWeaponItem() == Inventory->GetWeapon3()));
				Server.Bandage->Server_Use();
			})
			.UntilClient(TEXT("Only the fresh use heals the body"), 0, [](FState& Client)
			{
				TActorIterator<APlayerCharacter> It(Client.World);
				return It && !It->IsDoingLongAction() && FMath::IsNearlyEqual(It->GetHealth(), 90.f);
			})
			.ThenServer([this](FState& Server)
			{
				ASSERT_THAT(IsNear(90.f, Server.Body->GetHealth(), 0.001f));
				ASSERT_THAT(AreEqual(2, Server.Bandage->GetStackSize()));
				ASSERT_THAT(IsNotNull(Server.Body->GetWeaponItem()));
			});
	}

	TEST_METHOD(FastArrayDeltaReplicationNotifiesClientOnAddMoveRemove)
	{
		Network
			.ThenServer([this](FState& Server)
			{
				UClass* Class = LoadClass<APlayerCharacter>(nullptr,
					TEXT("/Game/Pawns/PlayerCharacter/PlayerCharacterBP.PlayerCharacterBP_C"));
				Server.Body = SpawnBody(Server, 0, Class);
				ASSERT_THAT(IsNotNull(Server.Body.Get()));
				Server.Bandage = SpawnBandage(Server);
				ASSERT_THAT(IsNotNull(Server.Bandage.Get()));
			})
			.UntilClient(TEXT("Client 0 sees its pawn and binds OnContentsChanged"), 0, [](FState& Client)
			{
				auto* PC = Client.World->GetFirstPlayerController();
				TActorIterator<AMedicineItem> It(Client.World);
				if (!PC || !It) { return false; }
				Client.Body = Cast<APlayerCharacter>(PC->GetPawn());
				Client.Bandage = *It;
				if (!Client.Body.IsValid() || !Client.Body->IsLocallyControlled()) { return false; }
				auto* Inventory = Client.Body->FindComponentByClass<UInventoryComponent>();
				if (!Inventory) { return false; }
				Inventory->OnContentsChanged.AddLambda([&Client]() { ++Client.ContentsChangedCount; });
				return true;
			})
			.ThenServer([this](FState& Server)
			{
				auto* Inventory = Server.Body->FindComponentByClass<UInventoryComponent>();
				ASSERT_THAT(AreEqual(3, Inventory->TryPickup(Server.Bandage.Get())));
				ASSERT_THAT(IsTrue(Inventory->GetContents().At(FIntPoint(0, 0)) == Server.Bandage.Get()));
			})
			.UntilClient(TEXT("FastArray add delta replicates to client"), 0, [](FState& Client)
			{
				auto* Inventory = Client.Body->FindComponentByClass<UInventoryComponent>();
				return Inventory->GetContents().At(FIntPoint(0, 0)) == Client.Bandage.Get()
					&& Client.ContentsChangedCount >= 1;
			})
			.ThenClient(0, [](FState& Client)
			{
				Client.ContentsChangedCount = 0;
			})
			.ThenServer([this](FState& Server)
			{
				auto* Inventory = Server.Body->FindComponentByClass<UInventoryComponent>();
				Inventory->Server_MoveItem(Server.Bandage.Get(), ESlotType::ST_None, FIntPoint(1, 0));
				ASSERT_THAT(IsTrue(Inventory->GetContents().At(FIntPoint(1, 0)) == Server.Bandage.Get()));
			})
			.UntilClient(TEXT("FastArray change delta replicates new cell position"), 0, [](FState& Client)
			{
				auto* Inventory = Client.Body->FindComponentByClass<UInventoryComponent>();
				return Inventory->GetContents().At(FIntPoint(1, 0)) == Client.Bandage.Get()
					&& Inventory->GetContents().At(FIntPoint(0, 0)) == nullptr
					&& Client.ContentsChangedCount >= 1;
			})
			.ThenClient(0, [](FState& Client)
			{
				Client.ContentsChangedCount = 0;
			})
			.ThenServer([this](FState& Server)
			{
				auto* Inventory = Server.Body->FindComponentByClass<UInventoryComponent>();
				Inventory->Server_DropItem(Server.Bandage.Get());
				ASSERT_THAT(IsTrue(Inventory->GetContents().Backpack.IsEmpty()));
			})
			.UntilClient(TEXT("FastArray remove delta clears backpack on client"), 0, [](FState& Client)
			{
				auto* Inventory = Client.Body->FindComponentByClass<UInventoryComponent>();
				return Inventory->GetContents().Backpack.IsEmpty()
					&& Client.ContentsChangedCount >= 1;
			});
	}
};

#endif
