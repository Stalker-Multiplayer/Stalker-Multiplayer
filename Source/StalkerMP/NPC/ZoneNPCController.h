#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "ZoneNPCController.generated.h"

class AZoneNPCCharacter;
class AZoneShelterActor;
class UZoneBlowoutComponent;
struct FPathFollowingResult;
struct FZoneBlowoutState;

UENUM(BlueprintType)
enum class EZoneNPCState : uint8
{
	Roaming,
	SeekingShelter,
	InShelter,
	Returning
};

UCLASS(Blueprintable)
class STALKERMP_API AZoneNPCController : public AAIController
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	float ShelterAcceptanceRadius = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	bool bStayInShelterAfterBlowout = true;

	UFUNCTION(BlueprintPure, Category = "NPC")
	EZoneNPCState GetNPCState() const { return NPCState; }

	UFUNCTION(BlueprintPure, Category = "NPC")
	AZoneShelterActor* GetReservedShelter() const { return ReservedShelter.Get(); }

	UFUNCTION(BlueprintCallable, Category = "NPC")
	bool SeekShelter(AZoneShelterActor* PreferredShelter = nullptr);

	UFUNCTION(BlueprintCallable, Category = "NPC")
	void ReleaseReservedShelter();

	UFUNCTION(BlueprintCallable, Category = "NPC")
	void ReturnToHome();

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result) override;

private:
	void UnbindDelegates();
	void HandlePawnDead(AZoneNPCCharacter* DeadNPC);
	void HandleBlowoutPhaseChanged(const FZoneBlowoutState& State);

	EZoneNPCState NPCState = EZoneNPCState::Roaming;
	FVector HomeLocation = FVector::ZeroVector;
	TWeakObjectPtr<AZoneShelterActor> ReservedShelter;
	TWeakObjectPtr<AZoneNPCCharacter> ObservedNPC;
	TWeakObjectPtr<UZoneBlowoutComponent> ObservedBlowoutComponent;
	FDelegateHandle DeathDelegateHandle;
	FDelegateHandle BlowoutDelegateHandle;
};
