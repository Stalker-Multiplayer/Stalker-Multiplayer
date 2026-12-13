// Fill out your copyright notice in the Description page of Project Settings.


#include "BRSafeZoneActor.h"

#include "StalkerMP/Items/BaseItem.h"

#include "Components/StaticMeshComponent.h"
#include "Curves/CurveFloat.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

// Sets default values
ABRSafeZoneActor::ABRSafeZoneActor()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.bAllowTickOnDedicatedServer = false;
	bReplicates = true;
	SetNetCullDistanceSquared(40000000000.0f);

	StaticMeshOutside = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMeshOutside"));
	StaticMeshOutside->SetCollisionProfileName("NoCollision");
	StaticMeshOutside->SetEnableGravity(false);
	StaticMeshOutside->bApplyImpulseOnDamage = false;
	StaticMeshOutside->CanCharacterStepUpOn = ECanBeCharacterBase::ECB_No;
	StaticMeshOutside->SetCanEverAffectNavigation(false);
	StaticMeshOutside->bCastStaticShadow = false;
	StaticMeshOutside->SetCastShadow(false);
	RootComponent = StaticMeshOutside;

	StaticMeshInside = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMeshInside"));
	StaticMeshInside->SetCollisionProfileName("NoCollision");
	StaticMeshInside->SetEnableGravity(false);
	StaticMeshInside->bApplyImpulseOnDamage = false;
	StaticMeshInside->CanCharacterStepUpOn = ECanBeCharacterBase::ECB_No;
	StaticMeshInside->SetCanEverAffectNavigation(false);
	StaticMeshInside->bCastStaticShadow = false;
	StaticMeshInside->SetCastShadow(false);
	StaticMeshInside->SetupAttachment(StaticMeshOutside);
}

void ABRSafeZoneActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(ABRSafeZoneActor, PlaybackPosition, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ABRSafeZoneActor, Params, COND_InitialOnly);
}

void ABRSafeZoneActor::BeginPlay()
{
	Super::BeginPlay();

	ChangingSizeTimeline = NewObject<UTimelineComponent>(this, FName("SizeTimeline"));
	ChangingSizeTimeline->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	this->BlueprintCreatedComponents.Add(ChangingSizeTimeline); // Add to array so it gets saved
	ChangingSizeTimeline->SetTimelineLengthMode(ETimelineLengthMode::TL_TimelineLength);
	ChangingSizeTimeline->SetLooping(false);
	ChangingSizeTimeline->RegisterComponent();

	ChangingSizeCurve = NewObject<UCurveFloat>();
	FOnTimelineFloat onSizeChangeCallback;
	onSizeChangeCallback.BindUFunction(this, FName{ TEXT("UpdateSize") });
	ChangingSizeTimeline->AddInterpFloat(ChangingSizeCurve, onSizeChangeCallback);

	// Initial-only properties are available at client BeginPlay, even if a default value skipped its notify.
	if (!HasAuthority() && !PlaybackPositionReplicated)
	{
		PlaybackPosition = FMath::Max(PlaybackPosition, 0.0f);
		PlaybackPositionReplicated = true;
	}
	OnEverythingReplicated();
}

void ABRSafeZoneActor::OnRep_PlaybackPosition()
{
	PlaybackPositionReplicated = true;
	OnEverythingReplicated();
}

void ABRSafeZoneActor::OnRep_Params()
{
	ParamsReplicated = true;
	OnEverythingReplicated();
}

void ABRSafeZoneActor::OnEverythingReplicated()
{
	if (ChangingSizeTimeline && ChangingSizeCurve && PlaybackPositionReplicated && ParamsReplicated)
	{
		const float TimelineLength = Params.Z + Params.W;

		ChangingSizeRichCurve = FRichCurve();
		ChangingSizeRichCurve.AddKey(0, 0);
		ChangingSizeRichCurve.AddKey(Params.Z, Params.X);
		if (Params.Y > 0 && Params.W > 0.5f)
		{
			ChangingSizeRichCurve.AddKey(TimelineLength - 0.5, Params.Y);
		}
		FKeyHandle ZeroKey = ChangingSizeRichCurve.AddKey(TimelineLength, 0);
		ChangingSizeRichCurve.SetKeyInterpMode(ZeroKey, ERichCurveInterpMode::RCIM_Cubic);

		ChangingSizeCurve->FloatCurve = ChangingSizeRichCurve;
		ChangingSizeTimeline->SetTimelineLength(TimelineLength);
		ChangingSizeTimeline->SetPlaybackPosition(FMath::Clamp(PlaybackPosition, 0.0f, TimelineLength), false, true);

		ChangingSizeTimeline->Play();
	}
}

void ABRSafeZoneActor::UpdateSize(float Size)
{
	SetActorScale3D(FVector(Size, Size, Size));

	if (HasAuthority()) {
		PlaybackPosition = ChangingSizeTimeline->GetPlaybackPosition();

		if (ChangingSizeTimeline->GetTimelineLength() > 0 && PlaybackPosition >= ChangingSizeTimeline->GetTimelineLength())
		{
			if (SpawnArtefactOnDestroy)
			{
				FTransform SpawnTransform;
				SpawnTransform.SetLocation(GetActorLocation() + FVector(0, 0, SpawnArtefactZOffset));

				FActorSpawnParameters SpawnInfo = FActorSpawnParameters();
				SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

				GetWorld()->SpawnActor<ABaseItem>(ArtefactItemClass, SpawnTransform, SpawnInfo);
			}
			Destroy();
		}
	}
}

void ABRSafeZoneActor::SetParams(float FullSize, float FinalSize, int ExpandDuration, int ShrinkDuration, bool SpawnArtefact)
{
	if (!HasAuthority())
	{
		return;
	}

	Params.X = FullSize;
	Params.Y = FinalSize;
	Params.Z = FMath::Max(static_cast<float>(ExpandDuration), 0.01f);
	Params.W = FMath::Max(static_cast<float>(ShrinkDuration), 0.01f);
	SpawnArtefactOnDestroy = SpawnArtefact;

	// Zero differs from the initial -1 sentinel, including when replicated before the first tick.
	PlaybackPosition = 0.0f;
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_PlaybackPosition();
		OnRep_Params();
	}
	else
	{
		// Dedicated servers need the size curve for damage checks and artefact spawning.
		PlaybackPositionReplicated = true;
		ParamsReplicated = true;
		OnEverythingReplicated();
	}
}
