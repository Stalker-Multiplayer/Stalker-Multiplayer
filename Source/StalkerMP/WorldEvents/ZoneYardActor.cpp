#include "StalkerMP/WorldEvents/ZoneYardActor.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "StalkerMP/GameModes/BaseGameState.h"
#include "StalkerMP/Hazards/ZoneHazardVolume.h"
#include "StalkerMP/WorldEvents/ZoneBlowoutComponent.h"

AZoneYardActor::AZoneYardActor()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

void AZoneYardActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(AZoneYardActor, VariantIndex, Params);
}

void AZoneYardActor::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		const int32 ClampedIndex = FMath::Clamp(VariantIndex, 0, 1);
		if (VariantIndex != ClampedIndex)
		{
			VariantIndex = ClampedIndex;
			MARK_PROPERTY_DIRTY_FROM_NAME(AZoneYardActor, VariantIndex, this);
		}
		ApplyVariantToHazards();
	}

	if (const UWorld* World = GetWorld())
	{
		if (ABaseGameState* GameState = World->GetGameState<ABaseGameState>())
		{
			if (UZoneBlowoutComponent* BlowoutComponent = GameState->GetBlowoutComponent())
			{
				BoundBlowoutComponent = BlowoutComponent;
				PhaseChangedHandle = BlowoutComponent->OnPhaseChanged.AddUObject(this, &AZoneYardActor::HandleBlowoutPhaseChanged);
			}
		}
	}
}

void AZoneYardActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UZoneBlowoutComponent* BlowoutComponent = BoundBlowoutComponent.Get())
	{
		BlowoutComponent->OnPhaseChanged.Remove(PhaseChangedHandle);
	}
	BoundBlowoutComponent.Reset();
	PhaseChangedHandle.Reset();

	Super::EndPlay(EndPlayReason);
}

void AZoneYardActor::SetActiveVariant(int32 NewVariantIndex)
{
	if (!HasAuthority())
	{
		return;
	}

	VariantIndex = FMath::Clamp(NewVariantIndex, 0, 1);
	MARK_PROPERTY_DIRTY_FROM_NAME(AZoneYardActor, VariantIndex, this);
	ApplyVariantToHazards();
	OnVariantChanged(VariantIndex);
	ForceNetUpdate();
}

void AZoneYardActor::OnRep_VariantIndex()
{
	OnVariantChanged(VariantIndex);
}

void AZoneYardActor::ApplyVariantToHazards()
{
	const bool bEnableVariantA = (VariantIndex == 0);
	for (AZoneHazardVolume* Hazard : VariantAHazards)
	{
		if (IsValid(Hazard))
		{
			Hazard->SetHazardActive(bEnableVariantA);
		}
	}
	for (AZoneHazardVolume* Hazard : VariantBHazards)
	{
		if (IsValid(Hazard))
		{
			Hazard->SetHazardActive(!bEnableVariantA);
		}
	}
}

void AZoneYardActor::HandleBlowoutPhaseChanged(const FZoneBlowoutState& State)
{
	if (HasAuthority() && State.Phase == EZoneBlowoutPhase::Aftermath && State.EventNumber > LastProcessedEventNumber)
	{
		LastProcessedEventNumber = State.EventNumber;
		SetActiveVariant(VariantIndex == 0 ? 1 : 0);
	}
}
