#pragma once

#include "CoreMinimal.h"
#include "StalkerMP/Hazards/ZoneHazardVolume.h"
#include "TimerManager.h"
#include "ZoneReactiveAnomaly.generated.h"

class UAudioComponent;
class ULineBatchComponent;
class UNiagaraSystem;
class UPointLightComponent;
class USoundBase;

UENUM(BlueprintType)
enum class EZoneAnomalyState : uint8
{
	Ready,
	Triggered,
	Cooldown
};

UCLASS(Blueprintable)
class STALKERMP_API AZoneReactiveAnomaly : public AZoneHazardVolume
{
	GENERATED_BODY()

public:
	AZoneReactiveAnomaly();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Hazard|Anomaly")
	EZoneAnomalyState GetAnomalyState() const { return AnomalyState; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Hazard|Anomaly")
	void OnAnomalyStateChanged(EZoneAnomalyState NewState);

	UFUNCTION(BlueprintImplementableEvent, Category = "Hazard|Anomaly")
	void OnAnomalyDischarged();

	void SetTriggerDelay(float NewDelay) { TriggerDelay = FMath::Max(0.f, NewDelay); }
	void SetCooldownDuration(float NewCooldown) { CooldownDuration = FMath::Max(0.05f, NewCooldown); }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_AnomalyState, Category = "Hazard|Anomaly")
	EZoneAnomalyState AnomalyState = EZoneAnomalyState::Ready;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard|Anomaly", meta = (ClampMin = "0.0"))
	float TriggerDelay = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard|Anomaly", meta = (ClampMin = "0.05"))
	float CooldownDuration = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard|Anomaly", meta = (ClampMin = "0.0"))
	float ImpulseStrength = 600.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hazard|Audio")
	TObjectPtr<UAudioComponent> AmbientAudioComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard|Audio")
	TObjectPtr<USoundBase> AmbientSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard|Audio")
	TObjectPtr<USoundBase> DischargeSound;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hazard|Visual")
	TObjectPtr<UPointLightComponent> AnomalyLight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard|Visual", meta = (ClampMin = "0.0"))
	float IdleLightIntensity = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard|Visual", meta = (ClampMin = "0.0"))
	float IdleArcLightIntensity = 3800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard|Visual", meta = (ClampMin = "0.0"))
	float DischargeLightIntensity = 45000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard|Visual", meta = (ClampMin = "0.05"))
	float DischargeFlashDuration = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard|Visual")
	bool bEnableElectricVFX = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard|Visual", meta = (ClampMin = "0.0"))
	float VisualCullDistance = 6000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard|Visual")
	TObjectPtr<UNiagaraSystem> IdleSparkParticleSystem;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard|Visual", meta = (ClampMin = "0.1"))
	float IdleSparkParticleScale = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard|Visual")
	TObjectPtr<UNiagaraSystem> DischargeParticleSystem;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard|Visual", meta = (ClampMin = "0.1"))
	float DischargeParticleScale = 2.0f;

	virtual void BeginPlay() override;
	virtual void OnHazardActivated() override;
	virtual void OnHazardDeactivated() override;
	virtual void HandleActorEnteredHazard(AActor* Actor) override;
	virtual void HandleActorExitedHazard(AActor* Actor) override;

	UFUNCTION()
	void OnRep_AnomalyState();

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_OnAnomalyDischarged();

private:
	bool CanActorTriggerAnomaly(const AActor* Actor) const;
	void TryTriggerFromOverlappingActors();
	void TriggerAnomaly();
	void Discharge();
	void ResetToReady();
	void SetAnomalyState(EZoneAnomalyState NewState);
	void UpdateAmbientAudio();
	void UpdateVisualState();
	bool IsWithinVisualCullDistance() const;
	void SetupElectricVFX();
	void SpawnLightningBolt(const FVector& Start, const FVector& End, float LifeTime, float CoreThickness, float GlowThickness, float IntensityScale, int32 MaxBranches);
	void SpawnIdleArc();
	void SpawnDischargeBurst(int32 BoltCount);
	void ClearElectricVFX();
	void EndDischargeFlash();
	void ClearTimers();

	FTimerHandle TriggerTimerHandle;
	FTimerHandle CooldownTimerHandle;
	FTimerHandle FlashTimerHandle;

	UPROPERTY(Transient)
	TObjectPtr<ULineBatchComponent> LightningBatch;

	float NextIdleArcDelay = 0.15f;
	float NextIdleSparkDelay = 0.7f;
	float IdleArcFlashRemaining = 0.f;
	float DischargeVisualTimeRemaining = 0.f;
	float DischargeBurstArcTimer = 0.f;
	bool bVisualsCulled = false;
};
