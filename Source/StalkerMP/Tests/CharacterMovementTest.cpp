#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Components/ActorTestSpawner.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/Pawns/PlayerCharacter/StalkerCharacterMovementComponent.h"

TEST_CLASS_WITH_FLAGS(SavedMovement, "StalkerMP.Movement", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
{
	FActorTestSpawner Spawner;

	TEST_METHOD(KeepChangesBetweenAdjacentMoves)
	{
		UClass* Class = LoadClass<APlayerCharacter>(nullptr,
			TEXT("/Game/Pawns/PlayerCharacter/PlayerCharacterBP.PlayerCharacterBP_C"));
		ASSERT_THAT(IsNotNull(Class));
		auto& Body = Spawner.SpawnActor<APlayerCharacter>({}, Class);
		auto* Movement = Cast<UStalkerCharacterMovementComponent>(Body.GetCharacterMovement());
		ASSERT_THAT(IsNotNull(Movement));
		auto* Data = static_cast<FNetworkPredictionData_Client_Character*>(Movement->GetPredictionData_Client());
		ASSERT_THAT(IsNotNull(Data));
		using FMove = FSavedMove_Character;
		constexpr uint8 Walk = FMove::FLAG_Custom_0;
		constexpr uint8 Sprint = FMove::FLAG_Custom_1;
		constexpr uint8 Forward = FMove::FLAG_Custom_2;

		Movement->UpdateFromCompressedFlags(Walk);
		ASSERT_THAT(IsTrue(Body.GetMovingMode() == EMovingMode::Walking));
		FSavedMovePtr First = Data->AllocateNewMove();
		First->SetMoveFor(&Body, 0.016f, FVector::ForwardVector, *Data);
		Movement->UpdateFromCompressedFlags(Sprint);
		ASSERT_THAT(IsTrue(Body.GetMovingMode() == EMovingMode::SprintingToSide));
		Movement->UpdateFromCompressedFlags(Sprint | Forward);
		ASSERT_THAT(IsTrue(Body.GetMovingMode() == EMovingMode::Sprinting));
		FSavedMovePtr Second = Data->AllocateNewMove();
		Second->SetMoveFor(&Body, 0.016f, FVector::ForwardVector, *Data);
		ASSERT_THAT(IsFalse(First->CanCombineWith(Second, &Body, 0.125f)));
		Movement->UpdateFromCompressedFlags(First->GetCompressedFlags());
		ASSERT_THAT(IsTrue(Body.GetMovingMode() == EMovingMode::Walking));
		Movement->UpdateFromCompressedFlags(Second->GetCompressedFlags());
		ASSERT_THAT(IsTrue(Body.GetMovingMode() == EMovingMode::Sprinting));
		Second->Clear();
		Movement->UpdateFromCompressedFlags(Second->GetCompressedFlags());
		ASSERT_THAT(IsTrue(Body.GetMovingMode() == EMovingMode::Running));
	}
};

#endif
