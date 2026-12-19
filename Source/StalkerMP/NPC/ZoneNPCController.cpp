#include "ZoneNPCController.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "Navigation/PathFollowingComponent.h"
#include "StalkerMP/NPC/ZoneNPCCharacter.h"
#include "StalkerMP/NPC/ZoneShelterActor.h"
#include "StalkerMP/WorldEvents/ZoneBlowoutComponent.h"
#include "StalkerMP/WorldEvents/ZoneBlowoutTypes.h"

void AZoneNPCController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	UnbindDelegates();

	if (!InPawn)
	{
		return;
	}

	HomeLocation = InPawn->GetActorLocation();
	NPCState = EZoneNPCState::Roaming;

	if (AZoneNPCCharacter* NPC = Cast<AZoneNPCCharacter>(InPawn))
	{
		ObservedNPC = NPC;
		DeathDelegateHandle = NPC->OnNPCDead.AddUObject(this, &AZoneNPCController::HandlePawnDead);
	}

	if (UWorld* World = GetWorld())
	{
		if (AGameStateBase* GameState = World->GetGameState())
		{
			if (UZoneBlowoutComponent* BlowoutComponent = GameState->FindComponentByClass<UZoneBlowoutComponent>())
			{
				ObservedBlowoutComponent = BlowoutComponent;
				BlowoutDelegateHandle = BlowoutComponent->OnPhaseChanged.AddUObject(
					this, &AZoneNPCController::HandleBlowoutPhaseChanged);

				const EZoneBlowoutPhase CurrentPhase = BlowoutComponent->GetBlowoutState().Phase;
				if (CurrentPhase == EZoneBlowoutPhase::Warning || CurrentPhase == EZoneBlowoutPhase::Active)
				{
					SeekShelter();
				}
			}
		}
	}
}

void AZoneNPCController::OnUnPossess()
{
	UnbindDelegates();
	ReleaseReservedShelter();

	Super::OnUnPossess();
}

void AZoneNPCController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindDelegates();
	ReleaseReservedShelter();

	Super::EndPlay(EndPlayReason);
}

void AZoneNPCController::UnbindDelegates()
{
	if (AZoneNPCCharacter* NPC = ObservedNPC.Get())
	{
		NPC->OnNPCDead.Remove(DeathDelegateHandle);
	}
	DeathDelegateHandle.Reset();
	ObservedNPC.Reset();

	if (UZoneBlowoutComponent* BlowoutComponent = ObservedBlowoutComponent.Get())
	{
		BlowoutComponent->OnPhaseChanged.Remove(BlowoutDelegateHandle);
	}
	BlowoutDelegateHandle.Reset();
	ObservedBlowoutComponent.Reset();
}

bool AZoneNPCController::SeekShelter(AZoneShelterActor* PreferredShelter)
{
	APawn* ControlledPawn = GetPawn();
	UWorld* World = GetWorld();
	if (!HasAuthority() || !ControlledPawn || !World)
	{
		return false;
	}

	if (const AZoneNPCCharacter* NPC = Cast<AZoneNPCCharacter>(ControlledPawn))
	{
		if (NPC->IsDead())
		{
			return false;
		}
	}

	const FVector PawnLocation = ControlledPawn->GetActorLocation();
	TArray<AZoneShelterActor*> Candidates;

	if (IsValid(PreferredShelter))
	{
		Candidates.Add(PreferredShelter);
	}

	TArray<AZoneShelterActor*> WorldShelters;
	for (TActorIterator<AZoneShelterActor> It(World); It; ++It)
	{
		AZoneShelterActor* Shelter = *It;
		if (IsValid(Shelter) && Shelter != PreferredShelter)
		{
			WorldShelters.Add(Shelter);
		}
	}

	WorldShelters.Sort([&PawnLocation](const AZoneShelterActor& A, const AZoneShelterActor& B)
	{
		return FVector::DistSquared(PawnLocation, A.GetActorLocation())
			< FVector::DistSquared(PawnLocation, B.GetActorLocation());
	});

	Candidates.Append(WorldShelters);

	for (AZoneShelterActor* Candidate : Candidates)
	{
		int32 SlotIndex = INDEX_NONE;
		FVector TargetLocation = FVector::ZeroVector;
		if (Candidate->TryReserveSlot(ControlledPawn, SlotIndex, TargetLocation))
		{
			if (AZoneShelterActor* PreviousShelter = ReservedShelter.Get())
			{
				if (PreviousShelter != Candidate)
				{
					PreviousShelter->ReleaseSlot(ControlledPawn);
				}
			}

			ReservedShelter = Candidate;

			if (FVector::DistSquared(PawnLocation, TargetLocation) <= FMath::Square(ShelterAcceptanceRadius))
			{
				NPCState = EZoneNPCState::InShelter;
				StopMovement();
			}
			else
			{
				NPCState = EZoneNPCState::SeekingShelter;
				MoveToLocation(TargetLocation, ShelterAcceptanceRadius);
			}

			return true;
		}
	}

	return false;
}

void AZoneNPCController::ReleaseReservedShelter()
{
	if (AZoneShelterActor* Shelter = ReservedShelter.Get())
	{
		if (const APawn* ControlledPawn = GetPawn())
		{
			Shelter->ReleaseSlot(ControlledPawn);
		}
	}

	ReservedShelter.Reset();
}

void AZoneNPCController::ReturnToHome()
{
	ReleaseReservedShelter();
	NPCState = EZoneNPCState::Returning;
	MoveToLocation(HomeLocation, ShelterAcceptanceRadius);
}

void AZoneNPCController::OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result)
{
	Super::OnMoveCompleted(RequestID, Result);

	if (Result.IsSuccess())
	{
		if (NPCState == EZoneNPCState::SeekingShelter)
		{
			NPCState = EZoneNPCState::InShelter;
		}
		else if (NPCState == EZoneNPCState::Returning)
		{
			NPCState = EZoneNPCState::Roaming;
		}
	}
}

void AZoneNPCController::HandlePawnDead(AZoneNPCCharacter* DeadNPC)
{
	StopMovement();
	ReleaseReservedShelter();
}

void AZoneNPCController::HandleBlowoutPhaseChanged(const FZoneBlowoutState& State)
{
	switch (State.Phase)
	{
	case EZoneBlowoutPhase::Warning:
	case EZoneBlowoutPhase::Active:
		SeekShelter();
		break;

	case EZoneBlowoutPhase::Aftermath:
		if (!bStayInShelterAfterBlowout)
		{
			ReturnToHome();
		}
		break;

	case EZoneBlowoutPhase::Calm:
	default:
		break;
	}
}
