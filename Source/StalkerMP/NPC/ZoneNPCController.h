#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "TimerManager.h"
#include "ZoneNPCController.generated.h"

class AZoneNPCCharacter;
class AZoneShelterActor;
class UAIPerceptionComponent;
class UAISenseConfig_Damage;
class UAISenseConfig_Hearing;
class UAISenseConfig_Sight;
class UStateTreeAIComponent;
class UZoneBlowoutComponent;
struct FPathFollowingResult;
struct FZoneBlowoutState;

UENUM(BlueprintType)
enum class EZoneNPCState : uint8
{
	Roaming,
	SeekingShelter,
	InShelter,
	Returning,
	ReactingToThreat
};

UENUM(BlueprintType)
enum class EZoneNPCBehaviorProfile : uint8
{
	Cautious,
	Investigate,
	Aggressive
};

UCLASS(Blueprintable)
class STALKERMP_API AZoneNPCController : public AAIController
{
	GENERATED_BODY()

public:
	AZoneNPCController();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	float ShelterAcceptanceRadius = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	bool bStayInShelterAfterBlowout = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|AI")
	EZoneNPCBehaviorProfile BehaviorProfile = EZoneNPCBehaviorProfile::Cautious;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|AI", meta = (ClampMin = "1.0"))
	float ThreatMemoryDuration = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|AI", meta = (ClampMin = "100.0"))
	float FleeDistance = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|AI", meta = (ClampMin = "50.0"))
	float EngageAcceptanceRadius = 150.f;

	UFUNCTION(BlueprintPure, Category = "NPC")
	EZoneNPCState GetNPCState() const { return NPCState; }

	UFUNCTION(BlueprintPure, Category = "NPC")
	AZoneShelterActor* GetReservedShelter() const { return ReservedShelter.Get(); }

	UFUNCTION(BlueprintPure, Category = "NPC|AI")
	UStateTreeAIComponent* GetStateTreeComponent() const { return StateTreeComponent; }

	UFUNCTION(BlueprintPure, Category = "NPC|AI")
	bool IsBlowoutThreatActive() const { return bBlowoutThreatActive; }

	UFUNCTION(BlueprintPure, Category = "NPC|AI")
	bool HasActiveThreat() const { return bHasActiveThreat; }

	UFUNCTION(BlueprintPure, Category = "NPC|AI")
	AActor* GetCurrentThreatActor() const { return CurrentThreatActor.Get(); }

	UFUNCTION(BlueprintPure, Category = "NPC|AI")
	FVector GetLastThreatLocation() const { return LastThreatLocation; }

	UFUNCTION(BlueprintPure, Category = "NPC|AI")
	FVector GetHomeLocation() const { return HomeLocation; }

	UFUNCTION(BlueprintCallable, Category = "NPC")
	bool SeekShelter(AZoneShelterActor* PreferredShelter = nullptr);

	UFUNCTION(BlueprintCallable, Category = "NPC")
	void ReleaseReservedShelter();

	UFUNCTION(BlueprintCallable, Category = "NPC")
	void ReturnToHome();

	UFUNCTION(BlueprintCallable, Category = "NPC|AI")
	void ReactToThreat();

	UFUNCTION(BlueprintCallable, Category = "NPC|AI")
	void ClearThreat();

	UFUNCTION(BlueprintCallable, Category = "NPC|AI")
	void ReportThreatStimulus(AActor* ThreatActor, const FVector& StimulusLocation);

	UFUNCTION(BlueprintCallable, Category = "NPC|AI")
	void EvaluateBehaviorPriority();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|AI")
	TObjectPtr<UAIPerceptionComponent> ZonePerceptionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|AI")
	TObjectPtr<UStateTreeAIComponent> StateTreeComponent;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Hearing> HearingConfig;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Damage> DamageConfig;

	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result) override;

private:
	UFUNCTION()
	void HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	bool IsValidThreatActor(const AActor* Actor) const;
	void UnbindDelegates();
	void HandlePawnDead(AZoneNPCCharacter* DeadNPC);
	void HandleBlowoutPhaseChanged(const FZoneBlowoutState& State);
	void HandleThreatExpired();

	EZoneNPCState NPCState = EZoneNPCState::Roaming;
	FVector HomeLocation = FVector::ZeroVector;
	FVector LastThreatLocation = FVector::ZeroVector;
	bool bBlowoutThreatActive = false;
	bool bHasActiveThreat = false;
	TWeakObjectPtr<AActor> CurrentThreatActor;
	TWeakObjectPtr<AZoneShelterActor> ReservedShelter;
	TWeakObjectPtr<AZoneNPCCharacter> ObservedNPC;
	TWeakObjectPtr<UZoneBlowoutComponent> ObservedBlowoutComponent;
	FDelegateHandle DeathDelegateHandle;
	FDelegateHandle BlowoutDelegateHandle;
	FTimerHandle ThreatExpiryTimerHandle;
};
