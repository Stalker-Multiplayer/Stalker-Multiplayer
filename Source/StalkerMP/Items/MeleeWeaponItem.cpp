// Fill out your copyright notice in the Description page of Project Settings.


#include "MeleeWeaponItem.h"

#include "StalkerMP/Health/HealthComponent.h"
#include "StalkerMP/Items/ImpactFXConfig.h"
#include "StalkerMP/Levels/TerrainPhysMaterialData.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"


void AMeleeWeaponItem::BeginPlay()
{
	Super::BeginPlay();

	if (GetNetMode() != NM_DedicatedServer)
	{
		CachedTerrainData = Cast<ATerrainPhysMaterialData>(
			UGameplayStatics::GetActorOfClass(GetWorld(), ATerrainPhysMaterialData::StaticClass()));
	}
}


void AMeleeWeaponItem::FireOnce()
{
	if (!IsFiring || !CanFire())
	{
		GetWorld()->GetTimerManager().ClearTimer(ShootTimerHandle);
		IsInDelay = false;
		IsFiring = false;
		return;
	}

	FHitResult HitResult = SwipeForHit();

	CreateAttackEffects(true);
	TArray<int> attackIds;
	currentAttackId++;
	attackIds.Add(currentAttackId);
	Server_OnAttack(TArray<FTransform>(), attackIds);

	if (HitResult.Component.IsValid())
	{
		if (GetNetMode() != NM_DedicatedServer)
		{
			SpawnHitEffects(HitResult);
		}
		Server_SpawnHitEffects(HitResult);
		AActor* HitActor = HitResult.GetActor();
		if (Cast<APlayerCharacter>(HitActor)
			|| (IsValid(HitActor) && HitActor->CanBeDamaged() && HitActor->FindComponentByClass<UHealthComponent>()))
		{
			OnHit(HitResult, 1, currentAttackId);
		}
	}
}

FHitResult AMeleeWeaponItem::SwipeForHit()
{
	const float Step = SideLinetraceCountHalf > 0 ? static_cast<float>(HitAngle) / SideLinetraceCountHalf : 0.0f;
	for (int i = 0; i <= SideLinetraceCountHalf; ++i)
	{
		const int TraceCount = (i == 0) ? 1 : 2;
		for (int Side = 0; Side < TraceCount; ++Side)
		{
			const float Offset = Step * i * (Side == 0 ? 1.0f : -1.0f);
			const TArray<FHitResult> Hits = PlayerCharacter->LineTraceMulti(AttackCollisionChannel, HitDistance, Offset, true, false);
			for (const FHitResult& Hit : Hits)
			{
				if (Hit.Component.IsValid() && Hit.GetActor() != PlayerCharacter)
				{
					return Hit;
				}
			}
		}
	}

	return FHitResult();
}

bool AMeleeWeaponItem::IsValidHit(const FHitResult& SweepResult) const
{
	if (!Super::IsValidHit(SweepResult) || !SweepResult.Component.IsValid()
		|| SweepResult.Component->GetOwner() != SweepResult.GetActor())
	{
		return false;
	}

	const FVector Origin = PlayerCharacter->GetActorLocation();
	const float MaxReachSquared = FMath::Square(350.0f);
	// A large world mesh may have a distant pivot. Check its contact point instead.
	const bool bIsCharacter = Cast<ACharacter>(SweepResult.GetActor()) != nullptr;
	return FVector::DistSquared(Origin, SweepResult.ImpactPoint) <= MaxReachSquared
		&& (!bIsCharacter
			|| FVector::DistSquared(Origin, SweepResult.GetActor()->GetActorLocation()) <= MaxReachSquared);
}

void AMeleeWeaponItem::OnUnequipped()
{
	LastHitEffectAttackId = 0;
	Super::OnUnequipped();
}

void AMeleeWeaponItem::SpawnHitEffects(const FHitResult& SweepResult)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (!CachedTerrainData.IsValid())
	{
		CachedTerrainData = Cast<ATerrainPhysMaterialData>(
			UGameplayStatics::GetActorOfClass(World, ATerrainPhysMaterialData::StaticClass()));
	}

	UStalkerImpactFXConfig::SpawnImpactFX(World, SweepResult, CachedTerrainData.Get(), false);
}

void AMeleeWeaponItem::Server_SpawnHitEffects_Implementation(const FHitResult &SweepResult)
{
	if (HasAuthority() && server_attackIds.Num() > 0 && server_attackIds.Last() != LastHitEffectAttackId
		&& IsValidHit(SweepResult))
	{
		LastHitEffectAttackId = server_attackIds.Last();
		Multicast_SpawnHitEffects(SweepResult);
	}
}

bool AMeleeWeaponItem::Server_SpawnHitEffects_Validate(const FHitResult &SweepResult)
{
	return !SweepResult.ImpactPoint.ContainsNaN() && !SweepResult.Location.ContainsNaN();
}

void AMeleeWeaponItem::Multicast_SpawnHitEffects_Implementation(const FHitResult &SweepResult)
{
	if (GetNetMode() != NM_DedicatedServer && IsValid(PlayerCharacter) && !PlayerCharacter->IsLocallyControlled())
	{
		SpawnHitEffects(SweepResult);
	}
}
