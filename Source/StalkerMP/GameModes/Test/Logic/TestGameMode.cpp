// Fill out your copyright notice in the Description page of Project Settings.

#include "TestGameMode.h"

#include "StalkerMP/GameModes/Test/Logic/TestPlayerController.h"
#include "StalkerMP/GameModes/BaseGameState.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/Pawns/Spectator/Spectator.h"
#include "StalkerMP/Levels/WeatherActor.h"

#include "Kismet/KismetMathLibrary.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/PlayerStartPIE.h"
#include "EngineUtils.h"

// Called when the game starts or when spawned
void ATestGameMode::OnGamemodeLevelLoaded()
{
	Super::OnGamemodeLevelLoaded();

	/*for (TActorIterator<ATestLevelDataActor> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		ATestLevelDataActor* LevelDataActor = *ActorItr;

		break;
	}*/

	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), AllPlayerStarts);
}

FString ATestGameMode::GetGameModeName()
{
	return "Test";
}

void ATestGameMode::HandleStartingNewPlayer_Implementation(APlayerController* PlayerController)
{
	Super::HandleStartingNewPlayer_Implementation(PlayerController);

	APlayerStart* PlayerStart = PlayerStartPIE;
	if (!IsValid(PlayerStart) && AllPlayerStarts.Num() > 0)
	{
		PlayerStart = Cast<APlayerStart>(AllPlayerStarts[UKismetMathLibrary::RandomInteger(AllPlayerStarts.Num())]);
	}

	const FTransform SpawnTransform = IsValid(PlayerStart) ? PlayerStart->GetTransform() : FTransform::Identity;
	RespawnAsPawn(Cast<ATestPlayerController>(PlayerController), DefaultPawnClass, SpawnTransform);
}

void ATestGameMode::Logout(AController* Exiting)
{
	if (!Exiting)
	{
		return;
	}

	Super::Logout(Exiting);

	if (APawn* ExitingPawn = Exiting->GetPawn())
	{
		ExitingPawn->Destroy();
	}
}
