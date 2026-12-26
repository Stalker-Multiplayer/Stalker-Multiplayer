#include "ZoneReactiveAnomaly.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/LineBatchComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Perception/AISense_Hearing.h"
#include "Sound/SoundBase.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Hazards/ZoneHazardEffects.h"

AZoneReactiveAnomaly::AZoneReactiveAnomaly()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	HazardEffectClass = UZoneElectroDischargeEffect::StaticClass();
	DamagePerTick = 35.f;

	AmbientAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("AmbientAudio"));
	AmbientAudioComponent->SetupAttachment(RootComponent);
	AmbientAudioComponent->bAutoActivate = false;

	AnomalyLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("AnomalyLight"));
	AnomalyLight->SetupAttachment(RootComponent);
	AnomalyLight->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
	AnomalyLight->SetLightColor(FLinearColor(0.72f, 0.88f, 1.0f));
	AnomalyLight->SetAttenuationRadius(1200.f);
	AnomalyLight->SetIntensity(IdleLightIntensity);
	AnomalyLight->SetCastShadows(false);
}

void AZoneReactiveAnomaly::BeginPlay()
{
	Super::BeginPlay();

	if (!IsRunningDedicatedServer())
	{
		if (AmbientAudioComponent && AmbientSound)
		{
			AmbientAudioComponent->SetSound(AmbientSound);
		}
		if (bEnableElectricVFX)
		{
			SetupElectricVFX();
		}
		UpdateAmbientAudio();
		UpdateVisualState();
	}
}

void AZoneReactiveAnomaly::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(AZoneReactiveAnomaly, AnomalyState, Params);
}

void AZoneReactiveAnomaly::OnHazardActivated()
{
	SetAnomalyState(EZoneAnomalyState::Ready);
	UpdateAmbientAudio();
	UpdateVisualState();
	TryTriggerFromOverlappingActors();
}

void AZoneReactiveAnomaly::OnHazardDeactivated()
{
	ClearTimers();
	SetAnomalyState(EZoneAnomalyState::Ready);
	UpdateAmbientAudio();
	UpdateVisualState();
}

void AZoneReactiveAnomaly::HandleActorEnteredHazard(AActor* Actor)
{
	if (!HasAuthority() || !bHazardActive || AnomalyState != EZoneAnomalyState::Ready)
	{
		return;
	}

	if (CanActorTriggerAnomaly(Actor))
	{
		TriggerAnomaly();
	}
}

void AZoneReactiveAnomaly::HandleActorExitedHazard(AActor* Actor)
{
	// Reactive anomalies discharge on a timer rather than tracking continuous overlap handles.
}

void AZoneReactiveAnomaly::OnRep_AnomalyState()
{
	UpdateAmbientAudio();
	UpdateVisualState();
	OnAnomalyStateChanged(AnomalyState);
}

void AZoneReactiveAnomaly::Multicast_OnAnomalyDischarged_Implementation()
{
	if (!IsRunningDedicatedServer())
	{
		if (DischargeSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, DischargeSound, GetActorLocation());
		}

		const bool bVisible = IsWithinVisualCullDistance();
		if (bVisible && DischargeParticleSystem)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				GetWorld(),
				DischargeParticleSystem,
				GetActorLocation() + FVector(0.f, 0.f, 35.f),
				FRotator::ZeroRotator,
				FVector(DischargeParticleScale),
				true,
				true,
				ENCPoolMethod::AutoRelease);
		}

		DischargeVisualTimeRemaining = DischargeFlashDuration;
		DischargeBurstArcTimer = 0.07f;
		if (bVisible)
		{
			bVisualsCulled = false;
			SpawnDischargeBurst(12);
		}

		if (AnomalyLight)
		{
			AnomalyLight->SetVisibility(bVisible);
			AnomalyLight->SetAttenuationRadius(2400.f);
			AnomalyLight->SetIntensity(DischargeLightIntensity);
			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().SetTimer(
					FlashTimerHandle,
					this,
					&AZoneReactiveAnomaly::EndDischargeFlash,
					DischargeFlashDuration,
					false);
			}
		}
	}
	OnAnomalyDischarged();
}

bool AZoneReactiveAnomaly::CanActorTriggerAnomaly(const AActor* Actor) const
{
	if (!IsValid(Actor) || Actor == this)
	{
		return false;
	}

	if (UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor) != nullptr)
	{
		return true;
	}

	if (const UPrimitiveComponent* RootPrim = Cast<UPrimitiveComponent>(Actor->GetRootComponent()))
	{
		return RootPrim->Mobility == EComponentMobility::Movable
			&& (RootPrim->IsSimulatingPhysics() || RootPrim->GetCollisionObjectType() == ECC_PhysicsBody);
	}

	return false;
}

void AZoneReactiveAnomaly::TryTriggerFromOverlappingActors()
{
	if (!HasAuthority() || !bHazardActive || AnomalyState != EZoneAnomalyState::Ready || !HazardBounds)
	{
		return;
	}

	TArray<AActor*> OverlappingActors;
	HazardBounds->GetOverlappingActors(OverlappingActors);
	for (AActor* Actor : OverlappingActors)
	{
		if (CanActorTriggerAnomaly(Actor))
		{
			TriggerAnomaly();
			return;
		}
	}
}

void AZoneReactiveAnomaly::TriggerAnomaly()
{
	if (!HasAuthority() || !bHazardActive || AnomalyState != EZoneAnomalyState::Ready)
	{
		return;
	}

	SetAnomalyState(EZoneAnomalyState::Triggered);

	if (TriggerDelay <= KINDA_SMALL_NUMBER || !GetWorld())
	{
		Discharge();
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(
		TriggerTimerHandle,
		this,
		&AZoneReactiveAnomaly::Discharge,
		TriggerDelay,
		false);
}

void AZoneReactiveAnomaly::Discharge()
{
	if (!HasAuthority() || !bHazardActive)
	{
		return;
	}

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(TriggerTimerHandle);
	}

	SetAnomalyState(EZoneAnomalyState::Cooldown);
	Multicast_OnAnomalyDischarged();
	if (UWorld* World = GetWorld())
	{
		UAISense_Hearing::ReportNoiseEvent(World, GetActorLocation(), 1.0f, this, 1800.f, TEXT("AnomalyDischarge"));
	}

	if (HazardBounds)
	{
		TArray<AActor*> OverlappingActors;
		HazardBounds->GetOverlappingActors(OverlappingActors);
		const FVector Origin = GetActorLocation();

		for (AActor* Actor : OverlappingActors)
		{
			if (!IsValid(Actor) || Actor == this)
			{
				continue;
			}

			if (HazardEffectClass)
			{
				if (UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor);
					IsValid(TargetASC))
				{
					FGameplayEffectContextHandle Context = TargetASC->MakeEffectContext();
					Context.AddSourceObject(this);
					Context.AddInstigator(nullptr, this);

					const FGameplayEffectSpecHandle Spec = TargetASC->MakeOutgoingSpec(HazardEffectClass, 1.f, Context);
					if (Spec.IsValid())
					{
						Spec.Data->SetSetByCallerMagnitude(ZoneGameplayTags::Data_Damage, DamagePerTick);
						TargetASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
					}
				}
			}

			if (ImpulseStrength > 0.f)
			{
				FVector Outward = (Actor->GetActorLocation() - Origin).GetSafeNormal2D();
				if (Outward.IsNearlyZero())
				{
					Outward = FVector::ForwardVector;
				}
				const FVector ImpulseDir = (Outward + FVector(0.f, 0.f, 0.5f)).GetSafeNormal();

				if (ACharacter* Character = Cast<ACharacter>(Actor))
				{
					Character->LaunchCharacter(ImpulseDir * ImpulseStrength, false, false);
				}
				else if (UPrimitiveComponent* RootPrim = Cast<UPrimitiveComponent>(Actor->GetRootComponent());
					IsValid(RootPrim) && RootPrim->IsSimulatingPhysics())
				{
					RootPrim->AddImpulse(ImpulseDir * ImpulseStrength, NAME_None, true);
				}
			}
		}
	}

	if (GetWorld() && CooldownDuration > KINDA_SMALL_NUMBER)
	{
		GetWorld()->GetTimerManager().SetTimer(
			CooldownTimerHandle,
			this,
			&AZoneReactiveAnomaly::ResetToReady,
			CooldownDuration,
			false);
	}
	else
	{
		ResetToReady();
	}
}

void AZoneReactiveAnomaly::ResetToReady()
{
	if (!HasAuthority())
	{
		return;
	}

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(CooldownTimerHandle);
	}

	SetAnomalyState(EZoneAnomalyState::Ready);
	if (bHazardActive)
	{
		TryTriggerFromOverlappingActors();
	}
}

void AZoneReactiveAnomaly::SetAnomalyState(EZoneAnomalyState NewState)
{
	if (AnomalyState == NewState)
	{
		return;
	}

	AnomalyState = NewState;
	MARK_PROPERTY_DIRTY_FROM_NAME(AZoneReactiveAnomaly, AnomalyState, this);
	UpdateAmbientAudio();
	UpdateVisualState();
	OnAnomalyStateChanged(AnomalyState);
	ForceNetUpdate();
}

void AZoneReactiveAnomaly::UpdateVisualState()
{
	if (IsRunningDedicatedServer() || !AnomalyLight)
	{
		return;
	}
	if (DischargeVisualTimeRemaining > 0.f)
	{
		return;
	}
	if (UWorld* World = GetWorld(); World && World->GetTimerManager().IsTimerActive(FlashTimerHandle))
	{
		return;
	}

	if (!bHazardActive || AnomalyState == EZoneAnomalyState::Cooldown)
	{
		AnomalyLight->SetVisibility(false);
		ClearElectricVFX();
	}
	else if (AnomalyState == EZoneAnomalyState::Triggered)
	{
		AnomalyLight->SetVisibility(true);
		AnomalyLight->SetAttenuationRadius(1400.f);
		AnomalyLight->SetIntensity(FMath::Max(IdleLightIntensity * 6.0f, IdleArcLightIntensity));
	}
	else
	{
		AnomalyLight->SetVisibility(IdleLightIntensity > KINDA_SMALL_NUMBER || LightningBatch != nullptr);
		AnomalyLight->SetAttenuationRadius(900.f);
		AnomalyLight->SetIntensity(IdleLightIntensity);
	}
}

void AZoneReactiveAnomaly::SetupElectricVFX()
{
	if (IsRunningDedicatedServer() || !RootComponent)
	{
		return;
	}

	LightningBatch = NewObject<ULineBatchComponent>(this, TEXT("ElectroLightningBatch"));
	if (LightningBatch)
	{
		LightningBatch->SetupAttachment(RootComponent);
		LightningBatch->bCalculateAccurateBounds = false;
		LightningBatch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		LightningBatch->SetGenerateOverlapEvents(false);
		LightningBatch->RegisterComponent();

		NextIdleArcDelay = FMath::FRandRange(0.05f, 0.35f);
		NextIdleSparkDelay = FMath::FRandRange(0.4f, 1.4f);
		SetActorTickEnabled(true);
	}
}

void AZoneReactiveAnomaly::SpawnLightningBolt(
	const FVector& Start,
	const FVector& End,
	float LifeTime,
	float CoreThickness,
	float GlowThickness,
	float IntensityScale,
	int32 MaxBranches)
{
	if (!LightningBatch)
	{
		return;
	}

	const FVector Delta = End - Start;
	const float Dist = Delta.Size();
	if (Dist < 5.f)
	{
		return;
	}

	const FVector Dir = Delta / Dist;
	FVector Right, Up;
	Dir.FindBestAxisVectors(Right, Up);

	const int32 NumSegments = FMath::Clamp(FMath::RoundToInt(Dist / 22.f), 5, 12);
	const float JitterMax = FMath::Clamp(Dist * 0.16f, 6.f, 36.f);

	TArray<FVector> Points;
	Points.Reserve(NumSegments + 1);
	Points.Add(Start);
	for (int32 i = 1; i < NumSegments; ++i)
	{
		const float Alpha = static_cast<float>(i) / static_cast<float>(NumSegments);
		const float Envelope = FMath::Sin(Alpha * PI);
		const FVector BasePos = FMath::Lerp(Start, End, Alpha);
		const FVector Offset = (Right * FMath::FRandRange(-1.f, 1.f) + Up * FMath::FRandRange(-1.f, 1.f)) * (JitterMax * Envelope);
		Points.Add(BasePos + Offset);
	}
	Points.Add(End);

	const FLinearColor GlowColor(0.20f * IntensityScale, 0.72f * IntensityScale, 2.4f * IntensityScale, 1.f);
	const FLinearColor CoreColor(1.8f * IntensityScale, 2.8f * IntensityScale, 4.2f * IntensityScale, 1.f);

	TArray<FBatchedLine> Lines;
	Lines.Reserve(NumSegments * 2 + MaxBranches * 8);

	for (int32 i = 0; i < NumSegments; ++i)
	{
		Lines.Emplace(Points[i], Points[i + 1], GlowColor, LifeTime, GlowThickness, SDPG_World);
		Lines.Emplace(Points[i], Points[i + 1], CoreColor, LifeTime, CoreThickness, SDPG_World);
	}

	for (int32 b = 0; b < MaxBranches; ++b)
	{
		if (NumSegments < 4 || FMath::FRand() > 0.65f)
		{
			continue;
		}
		const int32 ForkIdx = FMath::RandRange(1, NumSegments - 2);
		const FVector ForkStart = Points[ForkIdx];
		const FVector BranchDir = (Dir * FMath::FRandRange(0.2f, 0.8f)
			+ Right * FMath::FRandRange(-0.9f, 0.9f)
			+ Up * FMath::FRandRange(-0.9f, 0.9f)).GetSafeNormal();
		const float BranchLen = Dist * FMath::FRandRange(0.25f, 0.50f);
		const int32 BranchSegs = FMath::RandRange(3, 5);

		FVector Prev = ForkStart;
		for (int32 s = 1; s <= BranchSegs; ++s)
		{
			const float Alpha = static_cast<float>(s) / static_cast<float>(BranchSegs);
			FVector Next = ForkStart + BranchDir * (BranchLen * Alpha)
				+ (Right * FMath::FRandRange(-1.f, 1.f) + Up * FMath::FRandRange(-1.f, 1.f)) * (JitterMax * 0.45f);
			Lines.Emplace(Prev, Next, GlowColor * 0.7f, LifeTime * 0.85f, GlowThickness * 0.65f, SDPG_World);
			Lines.Emplace(Prev, Next, CoreColor * 0.75f, LifeTime * 0.85f, CoreThickness * 0.65f, SDPG_World);
			Prev = Next;
		}
	}

	LightningBatch->DrawLines(Lines);
}

void AZoneReactiveAnomaly::SpawnIdleArc()
{
	if (!LightningBatch)
	{
		return;
	}

	const FVector Origin = GetActorLocation();
	const FVector Extent = HazardBounds ? HazardBounds->GetScaledBoxExtent() : FVector(150.f, 150.f, 120.f);
	const float MaxR = FMath::Clamp(FMath::Min(Extent.X, Extent.Y) * 0.85f, 50.f, 220.f);
	const float MaxZ = FMath::Clamp(Extent.Z * 0.9f, 45.f, 160.f);

	const float AngleA = FMath::FRandRange(0.f, TWO_PI);
	const float DistA = FMath::FRandRange(0.f, MaxR * 0.85f);
	const FVector Start = Origin + FVector(
		FMath::Cos(AngleA) * DistA,
		FMath::Sin(AngleA) * DistA,
		FMath::FRandRange(-MaxZ * 0.35f, MaxZ * 0.65f));

	const float AngleB = AngleA + FMath::FRandRange(0.5f, TWO_PI - 0.5f);
	const float DistB = FMath::FRandRange(MaxR * 0.2f, MaxR);
	const FVector End = Origin + FVector(
		FMath::Cos(AngleB) * DistB,
		FMath::Sin(AngleB) * DistB,
		FMath::FRandRange(-MaxZ * 0.35f, MaxZ * 0.85f));

	const bool bTriggered = (AnomalyState == EZoneAnomalyState::Triggered);
	const float LifeTime = bTriggered ? FMath::FRandRange(0.06f, 0.11f) : FMath::FRandRange(0.07f, 0.14f);
	SpawnLightningBolt(
		Start,
		End,
		LifeTime,
		bTriggered ? 1.6f : 1.1f,
		bTriggered ? 4.0f : 2.8f,
		bTriggered ? 1.5f : 1.0f,
		bTriggered ? 2 : 1);

	IdleArcFlashRemaining = FMath::Max(IdleArcFlashRemaining, LifeTime);
}

void AZoneReactiveAnomaly::SpawnDischargeBurst(int32 BoltCount)
{
	if (!LightningBatch)
	{
		return;
	}

	const FVector Origin = GetActorLocation() + FVector(0.f, 0.f, 50.f);
	const FVector Extent = HazardBounds ? HazardBounds->GetScaledBoxExtent() : FVector(150.f, 150.f, 120.f);
	const float MaxR = FMath::Clamp(FMath::Min(Extent.X, Extent.Y) * 1.15f, 90.f, 280.f);
	const float MaxZ = FMath::Clamp(Extent.Z * 1.1f, 70.f, 200.f);

	for (int32 i = 0; i < BoltCount; ++i)
	{
		const float Angle = (static_cast<float>(i) / FMath::Max(1, BoltCount)) * TWO_PI + FMath::FRandRange(-0.35f, 0.35f);
		const float Dist = FMath::FRandRange(MaxR * 0.55f, MaxR);
		const FVector Start = Origin + FVector(FMath::FRandRange(-20.f, 20.f), FMath::FRandRange(-20.f, 20.f), FMath::FRandRange(-20.f, 25.f));
		const FVector End = Origin + FVector(
			FMath::Cos(Angle) * Dist,
			FMath::Sin(Angle) * Dist,
			FMath::FRandRange(-MaxZ * 0.55f, MaxZ * 0.95f));

		SpawnLightningBolt(
			Start,
			End,
			FMath::FRandRange(0.14f, 0.28f),
			FMath::FRandRange(1.8f, 2.8f),
			FMath::FRandRange(4.5f, 7.0f),
			FMath::FRandRange(1.6f, 2.5f),
			2);
	}
}

void AZoneReactiveAnomaly::ClearElectricVFX()
{
	IdleArcFlashRemaining = 0.f;
	if (LightningBatch)
	{
		LightningBatch->Flush();
	}
}

bool AZoneReactiveAnomaly::IsWithinVisualCullDistance() const
{
	if (VisualCullDistance <= 0.f)
	{
		return true;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const APlayerController* LocalPC = World->GetFirstPlayerController();
	if (!LocalPC)
	{
		return false;
	}

	FVector ViewLocation = FVector::ZeroVector;
	if (const APlayerCameraManager* CameraManager = LocalPC->PlayerCameraManager)
	{
		ViewLocation = CameraManager->GetCameraLocation();
	}
	else
	{
		FRotator ViewRotation = FRotator::ZeroRotator;
		LocalPC->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}

	return FVector::DistSquared(GetActorLocation(), ViewLocation) <= FMath::Square(VisualCullDistance);
}

void AZoneReactiveAnomaly::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsRunningDedicatedServer() || !bEnableElectricVFX)
	{
		return;
	}

	// Early-out when inactive or in Cooldown (unless a discharge flash is still decaying).
	if (DischargeVisualTimeRemaining <= 0.f && (!bHazardActive || AnomalyState == EZoneAnomalyState::Cooldown))
	{
		if (IdleArcFlashRemaining > 0.f)
		{
			ClearElectricVFX();
		}
		return;
	}

	// Skip lightning generation/drawing when the local camera is beyond VisualCullDistance.
	if (!IsWithinVisualCullDistance())
	{
		if (DischargeVisualTimeRemaining > 0.f)
		{
			DischargeVisualTimeRemaining = FMath::Max(0.f, DischargeVisualTimeRemaining - DeltaTime);
		}
		if (!bVisualsCulled)
		{
			bVisualsCulled = true;
			ClearElectricVFX();
			if (AnomalyLight)
			{
				AnomalyLight->SetVisibility(false);
			}
		}
		return;
	}

	if (bVisualsCulled)
	{
		bVisualsCulled = false;
		UpdateVisualState();
	}

	// 1. Discharge decay + secondary lightning bursts
	if (DischargeVisualTimeRemaining > 0.f)
	{
		DischargeVisualTimeRemaining = FMath::Max(0.f, DischargeVisualTimeRemaining - DeltaTime);
		const float Norm = DischargeVisualTimeRemaining / FMath::Max(DischargeFlashDuration, KINDA_SMALL_NUMBER);

		if (DischargeVisualTimeRemaining > DischargeFlashDuration * 0.45f)
		{
			DischargeBurstArcTimer -= DeltaTime;
			if (DischargeBurstArcTimer <= 0.f)
			{
				DischargeBurstArcTimer = FMath::FRandRange(0.05f, 0.10f);
				SpawnDischargeBurst(5);
			}
		}

		if (AnomalyLight)
		{
			const float Flicker = FMath::FRandRange(0.72f, 1.0f);
			AnomalyLight->SetVisibility(true);
			AnomalyLight->SetAttenuationRadius(FMath::Lerp(900.f, 2400.f, Norm));
			AnomalyLight->SetIntensity(DischargeLightIntensity * Norm * Norm * Flicker);
		}
		return;
	}

	// 2. Inactive / Cooldown -> stay dark
	if (!bHazardActive || AnomalyState == EZoneAnomalyState::Cooldown)
	{
		return;
	}

	// 3. Ambient static micro-sparks floating in the volume
	if (LightningBatch && FMath::FRand() < (AnomalyState == EZoneAnomalyState::Triggered ? 0.85f : 0.45f))
	{
		const FVector Origin = GetActorLocation();
		const FVector Extent = HazardBounds ? HazardBounds->GetScaledBoxExtent() : FVector(150.f, 150.f, 120.f);
		const float MaxR = FMath::Clamp(FMath::Min(Extent.X, Extent.Y) * 0.85f, 50.f, 220.f);
		const float MaxZ = FMath::Clamp(Extent.Z * 0.85f, 45.f, 150.f);
		const float Angle = FMath::FRandRange(0.f, TWO_PI);
		const float Dist = FMath::FRandRange(0.f, MaxR);
		const FVector SparkPos = Origin + FVector(
			FMath::Cos(Angle) * Dist,
			FMath::Sin(Angle) * Dist,
			FMath::FRandRange(-MaxZ * 0.3f, MaxZ * 0.75f));

		LightningBatch->DrawPoint(
			SparkPos,
			FLinearColor(0.55f, 1.4f, 2.8f, 1.f),
			FMath::FRandRange(3.5f, 7.0f),
			SDPG_World,
			FMath::FRandRange(0.07f, 0.16f));
	}

	// 4. Periodic 3D lightning arcs
	NextIdleArcDelay -= DeltaTime;
	if (NextIdleArcDelay <= 0.f)
	{
		const int32 BurstCount = (AnomalyState == EZoneAnomalyState::Triggered || FMath::FRand() < 0.35f) ? 2 : 1;
		for (int32 b = 0; b < BurstCount; ++b)
		{
			SpawnIdleArc();
		}

		NextIdleArcDelay = (AnomalyState == EZoneAnomalyState::Triggered)
			? FMath::FRandRange(0.03f, 0.07f)
			: FMath::FRandRange(0.16f, 0.55f);
	}

	// 5. Occasional small Niagara sparklers burst in Ready
	if (IdleSparkParticleSystem)
	{
		NextIdleSparkDelay -= DeltaTime;
		if (NextIdleSparkDelay <= 0.f)
		{
			const FVector Origin = GetActorLocation();
			const FVector Extent = HazardBounds ? HazardBounds->GetScaledBoxExtent() : FVector(150.f, 150.f, 120.f);
			const float MaxR = FMath::Clamp(FMath::Min(Extent.X, Extent.Y) * 0.65f, 40.f, 180.f);
			const float Angle = FMath::FRandRange(0.f, TWO_PI);
			const float Dist = FMath::FRandRange(0.f, MaxR);
			const FVector SparkLoc = Origin + FVector(FMath::Cos(Angle) * Dist, FMath::Sin(Angle) * Dist, FMath::FRandRange(5.f, 55.f));

			UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				GetWorld(),
				IdleSparkParticleSystem,
				SparkLoc,
				FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f),
				FVector(IdleSparkParticleScale),
				true,
				true,
				ENCPoolMethod::AutoRelease);

			NextIdleSparkDelay = (AnomalyState == EZoneAnomalyState::Triggered)
				? FMath::FRandRange(0.15f, 0.3f)
				: FMath::FRandRange(0.9f, 2.0f);
		}
	}

	// 6. Sync light flicker to active 3D arcs
	IdleArcFlashRemaining = FMath::Max(0.f, IdleArcFlashRemaining - DeltaTime);
	const float ArcAlpha = FMath::Clamp(IdleArcFlashRemaining / 0.12f, 0.f, 1.f);
	if (AnomalyLight)
	{
		const float TargetIntensity = (AnomalyState == EZoneAnomalyState::Triggered)
			? FMath::Max(IdleArcLightIntensity * 1.5f, IdleArcLightIntensity * 2.5f * ArcAlpha)
			: IdleLightIntensity + IdleArcLightIntensity * ArcAlpha;
		AnomalyLight->SetVisibility(TargetIntensity > 5.f);
		AnomalyLight->SetAttenuationRadius(FMath::Lerp(650.f, 1250.f, ArcAlpha));
		AnomalyLight->SetIntensity(TargetIntensity);
	}
}

void AZoneReactiveAnomaly::EndDischargeFlash()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FlashTimerHandle);
	}
	DischargeVisualTimeRemaining = 0.f;
	UpdateVisualState();
}

void AZoneReactiveAnomaly::UpdateAmbientAudio()
{
	if (IsRunningDedicatedServer() || !AmbientAudioComponent || !AmbientSound)
	{
		return;
	}

	const bool bShouldPlay = bHazardActive && AnomalyState == EZoneAnomalyState::Ready;
	if (bShouldPlay)
	{
		if (!AmbientAudioComponent->IsPlaying())
		{
			AmbientAudioComponent->Play();
		}
	}
	else if (AmbientAudioComponent->IsPlaying())
	{
		AmbientAudioComponent->Stop();
	}
}

void AZoneReactiveAnomaly::ClearTimers()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TriggerTimerHandle);
		World->GetTimerManager().ClearTimer(CooldownTimerHandle);
		World->GetTimerManager().ClearTimer(FlashTimerHandle);
	}
}
