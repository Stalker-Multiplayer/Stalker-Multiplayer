// Fill out your copyright notice in the Description page of Project Settings.

#include "BaseGameMode.h"

#include "StalkerMP/StalkerMP.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "GameFramework/Pawn.h"

#include "Engine/World.h"


ABaseGameMode::ABaseGameMode()
{
	bUseSeamlessTravel = true;
	bPauseable = false;
}

APawn* ABaseGameMode::RespawnAsPawn(ABasePlayerController* PlayerController, TSubclassOf<APawn> PawnClass, FTransform SpawnTransform, bool AutoPossess, bool DestroyOldPawn)
{
	if (!IsValid(PlayerController) || !PawnClass)
	{
		return nullptr;
	}

	APawn* Previous = PlayerController->GetPawn();

	FActorSpawnParameters SpawnInfo = FActorSpawnParameters();
	if (DestroyOldPawn && IsValid(Previous))
	{
		// Dev Tools can request the previous capsule's location while it is still occupied.
		SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	}
	APawn* Pawn = GetWorld()->SpawnActor<APawn>(
		PawnClass, SpawnTransform.GetLocation(), FRotator(0, SpawnTransform.Rotator().Yaw, 0), SpawnInfo);

	if (AutoPossess && IsValid(Pawn))
	{
		PlayerController->Possess(Pawn);
		if (!IsValid(Pawn) || PlayerController->GetPawn() != Pawn)
		{
			UE_LOG(LogStalkerPlayer, Warning, TEXT("Failed to possess %s for %s"), *GetNameSafe(Pawn), *GetNameSafe(PlayerController));
			if (IsValid(Pawn) && !Pawn->GetController())
			{
				Pawn->Destroy();
			}
			if (IsValid(Previous) && !Previous->GetController() && !PlayerController->GetPawn())
			{
				PlayerController->Possess(Previous);
			}
			return nullptr;
		}
		PlayerController->ClientSetRotation(SpawnTransform.Rotator());
	}
	if (!IsValid(Pawn))
	{
		UE_LOG(LogStalkerPlayer, Warning, TEXT("Failed to spawn %s for %s"), *GetNameSafe(PawnClass.Get()), *GetNameSafe(PlayerController));
	}
	else
	{
		if (DestroyOldPawn && IsValid(Previous))
		{
			Previous->Destroy();
		}
		UE_LOG(LogStalkerPlayer, Log, TEXT("Spawned pawn=%s controller=%s"), *Pawn->GetName(), *PlayerController->GetName());
	}

	return Pawn;
}
