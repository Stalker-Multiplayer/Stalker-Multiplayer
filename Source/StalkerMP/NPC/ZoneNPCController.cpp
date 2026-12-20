#include "ZoneNPCController.h"

#include "Components/StateTreeAIComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "Navigation/PathFollowingComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Damage.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Damage.h"
#include "Perception/AISense_Hearing.h"
#include "Perception/AISense_Sight.h"
#include "StalkerMP/Hazards/ZoneHazardNavigation.h"
#include "StalkerMP/NPC/ZoneNPCCharacter.h"
#include "StalkerMP/NPC/ZoneShelterActor.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/WorldEvents/ZoneBlowoutComponent.h"
#include "StalkerMP/WorldEvents/ZoneBlowoutTypes.h"

AZoneNPCController::AZoneNPCController()
{
	DefaultNavigationFilterClass = UZoneHazardNavFilter::StaticClass();

	ZonePerceptionComponent = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("ZonePerceptionComponent"));
	SetPerceptionComponent(*ZonePerceptionComponent);

	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = 1800.f;
	SightConfig->LoseSightRadius = 2200.f;
	SightConfig->PeripheralVisionAngleDegrees = 70.f;
	SightConfig->SetMaxAge(8.f);
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;

	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
	HearingConfig->HearingRange = 2500.f;
	HearingConfig->SetMaxAge(10.f);
	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = true;

	DamageConfig = CreateDefaultSubobject<UAISenseConfig_Damage>(TEXT("DamageConfig"));
	DamageConfig->SetMaxAge(10.f);

	ZonePerceptionComponent->ConfigureSense(*SightConfig);
	ZonePerceptionComponent->ConfigureSense(*HearingConfig);
	ZonePerceptionComponent->ConfigureSense(*DamageConfig);
	ZonePerceptionComponent->SetDominantSense(SightConfig->GetSenseImplementation());

	StateTreeComponent = CreateDefaultSubobject<UStateTreeAIComponent>(TEXT("StateTreeComponent"));
	StateTreeComponent->SetStartLogicAutomatically(false);
	BrainComponent = StateTreeComponent;
}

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
	bBlowoutThreatActive = false;
	ClearThreat();

	if (ZonePerceptionComponent)
	{
		ZonePerceptionComponent->OnTargetPerceptionUpdated.AddUniqueDynamic(
			this, &AZoneNPCController::HandleTargetPerceptionUpdated);
	}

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
				bBlowoutThreatActive = (CurrentPhase == EZoneBlowoutPhase::Warning || CurrentPhase == EZoneBlowoutPhase::Active);
			}
		}
	}

	if (StateTreeComponent)
	{
		StateTreeComponent->StartLogic();
	}

	if (bBlowoutThreatActive)
	{
		EvaluateBehaviorPriority();
	}
}

void AZoneNPCController::OnUnPossess()
{
	if (StateTreeComponent && StateTreeComponent->IsRunning())
	{
		StateTreeComponent->StopLogic(TEXT("UnPossess"));
	}

	UnbindDelegates();
	ReleaseReservedShelter();
	ClearThreat();

	Super::OnUnPossess();
}

void AZoneNPCController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (StateTreeComponent && StateTreeComponent->IsRunning())
	{
		StateTreeComponent->StopLogic(TEXT("EndPlay"));
	}

	UnbindDelegates();
	ReleaseReservedShelter();
	ClearThreat();

	Super::EndPlay(EndPlayReason);
}

void AZoneNPCController::UnbindDelegates()
{
	if (ZonePerceptionComponent)
	{
		ZonePerceptionComponent->OnTargetPerceptionUpdated.RemoveDynamic(
			this, &AZoneNPCController::HandleTargetPerceptionUpdated);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ThreatExpiryTimerHandle);
	}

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

bool AZoneNPCController::IsValidThreatActor(const AActor* Actor) const
{
	if (!IsValid(Actor) || Actor == this || Actor == GetPawn())
	{
		return false;
	}

	if (const APlayerCharacter* Player = Cast<APlayerCharacter>(Actor))
	{
		return !Player->GetIsDead();
	}

	if (const AZoneNPCCharacter* OtherNPC = Cast<AZoneNPCCharacter>(Actor))
	{
		return false;
	}

	return true;
}

void AZoneNPCController::HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!HasAuthority() || !Stimulus.WasSuccessfullySensed())
	{
		return;
	}

	if (const AZoneNPCCharacter* NPC = ObservedNPC.Get(); NPC && NPC->IsDead())
	{
		return;
	}

	const FAISenseID SightID = UAISense::GetSenseID<UAISense_Sight>();
	const FAISenseID HearingID = UAISense::GetSenseID<UAISense_Hearing>();
	const FAISenseID DamageID = UAISense::GetSenseID<UAISense_Damage>();

	if (Stimulus.Type == SightID)
	{
		if (Cast<APlayerCharacter>(Actor) && IsValidThreatActor(Actor))
		{
			ReportThreatStimulus(Actor, Stimulus.StimulusLocation);
		}
	}
	else if (Stimulus.Type == HearingID || Stimulus.Type == DamageID)
	{
		if (Actor == nullptr || IsValidThreatActor(Actor))
		{
			ReportThreatStimulus(Actor, Stimulus.StimulusLocation);
		}
	}
}

void AZoneNPCController::ReportThreatStimulus(AActor* ThreatActor, const FVector& StimulusLocation)
{
	if (!HasAuthority())
	{
		return;
	}

	if (const AZoneNPCCharacter* NPC = ObservedNPC.Get(); NPC && NPC->IsDead())
	{
		return;
	}

	bHasActiveThreat = true;
	CurrentThreatActor = ThreatActor;
	LastThreatLocation = StimulusLocation;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			ThreatExpiryTimerHandle,
			this,
			&AZoneNPCController::HandleThreatExpired,
			ThreatMemoryDuration,
			false);
	}

	EvaluateBehaviorPriority();
}

void AZoneNPCController::ClearThreat()
{
	bHasActiveThreat = false;
	CurrentThreatActor.Reset();
	LastThreatLocation = FVector::ZeroVector;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ThreatExpiryTimerHandle);
	}
}

void AZoneNPCController::HandleThreatExpired()
{
	ClearThreat();
	EvaluateBehaviorPriority();
}

void AZoneNPCController::EvaluateBehaviorPriority()
{
	if (!HasAuthority() || !GetPawn())
	{
		return;
	}

	if (const AZoneNPCCharacter* NPC = ObservedNPC.Get(); NPC && NPC->IsDead())
	{
		return;
	}

	// If a StateTree asset is actively running on StateTreeComponent, it drives task execution.
	if (StateTreeComponent && StateTreeComponent->IsRunning())
	{
		return;
	}

	// Priority 1: Blowout (Warning / Active) overrides everything.
	if (bBlowoutThreatActive)
	{
		SeekShelter();
		return;
	}

	// Priority 2: Perceived threat (sight, gunshot hearing, damage).
	if (bHasActiveThreat)
	{
		ReactToThreat();
		return;
	}

	// Priority 3: Calm — return to home if not staying in shelter.
	if (NPCState == EZoneNPCState::ReactingToThreat || (!bStayInShelterAfterBlowout && (NPCState == EZoneNPCState::InShelter || NPCState == EZoneNPCState::SeekingShelter)))
	{
		ReturnToHome();
	}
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

void AZoneNPCController::ReactToThreat()
{
	APawn* ControlledPawn = GetPawn();
	if (!HasAuthority() || !ControlledPawn || !bHasActiveThreat)
	{
		return;
	}

	ReleaseReservedShelter();
	NPCState = EZoneNPCState::ReactingToThreat;

	const FVector ThreatLocation = CurrentThreatActor.IsValid()
		? CurrentThreatActor->GetActorLocation()
		: LastThreatLocation;

	switch (BehaviorProfile)
	{
	case EZoneNPCBehaviorProfile::Cautious:
	{
		FVector AwayDir = (ControlledPawn->GetActorLocation() - ThreatLocation).GetSafeNormal2D();
		if (AwayDir.IsNearlyZero())
		{
			AwayDir = -ControlledPawn->GetActorForwardVector().GetSafeNormal2D();
		}
		const FVector FleeDestination = ControlledPawn->GetActorLocation() + AwayDir * FleeDistance;
		MoveToLocation(FleeDestination, ShelterAcceptanceRadius);
		break;
	}
	case EZoneNPCBehaviorProfile::Aggressive:
		if (AActor* Threat = CurrentThreatActor.Get())
		{
			MoveToActor(Threat, EngageAcceptanceRadius);
		}
		else
		{
			MoveToLocation(ThreatLocation, EngageAcceptanceRadius);
		}
		break;
	case EZoneNPCBehaviorProfile::Investigate:
	default:
		MoveToLocation(ThreatLocation, EngageAcceptanceRadius);
		break;
	}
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
	if (StateTreeComponent && StateTreeComponent->IsRunning())
	{
		StateTreeComponent->StopLogic(TEXT("PawnDead"));
	}
	StopMovement();
	ReleaseReservedShelter();
	ClearThreat();
}

void AZoneNPCController::HandleBlowoutPhaseChanged(const FZoneBlowoutState& State)
{
	switch (State.Phase)
	{
	case EZoneBlowoutPhase::Warning:
	case EZoneBlowoutPhase::Active:
		bBlowoutThreatActive = true;
		EvaluateBehaviorPriority();
		break;

	case EZoneBlowoutPhase::Aftermath:
		bBlowoutThreatActive = false;
		EvaluateBehaviorPriority();
		break;

	case EZoneBlowoutPhase::Calm:
	default:
		bBlowoutThreatActive = false;
		break;
	}
}
