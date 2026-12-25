#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StalkerMP/WorldEvents/ZoneBlowoutTypes.h"
#include "ZoneBlowoutComponent.generated.h"

class UAudioComponent;
class USoundBase;
struct FStreamableHandle;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnBlowoutPhaseChanged, const FZoneBlowoutState&);

UCLASS(ClassGroup=(Zone), meta=(BlueprintSpawnableComponent))
class STALKERMP_API UZoneBlowoutComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UZoneBlowoutComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	FOnBlowoutPhaseChanged OnPhaseChanged;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blowout", meta = (ClampMin = "0.0"))
	float CalmDuration = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blowout", meta = (ClampMin = "0.0"))
	float WarningDuration = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blowout", meta = (ClampMin = "0.0"))
	float ActiveDuration = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blowout", meta = (ClampMin = "0.0"))
	float AftermathDuration = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blowout")
	bool bAutoCycleEnabled = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Blowout|Audio")
	TSoftObjectPtr<USoundBase> WarningPhaseSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Blowout|Audio")
	TSoftObjectPtr<USoundBase> ActivePhaseSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Blowout|Audio")
	TSoftObjectPtr<USoundBase> AftermathPhaseSound;

	const FZoneBlowoutState& GetBlowoutState() const { return BlowoutState; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Blowout")
	EZoneBlowoutPhase GetCurrentPhase() const { return BlowoutState.Phase; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Blowout")
	int32 GetEventNumber() const { return BlowoutState.EventNumber; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Blowout")
	float GetRemainingPhaseTime() const;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Blowout")
	void StartCycle(float InCalmDuration, float InWarningDuration, float InActiveDuration, float InAftermathDuration);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Blowout")
	void StopCycle();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Blowout")
	void TriggerBlowoutNow();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Blowout")
	void AdvancePhaseNow();

protected:
	UPROPERTY(ReplicatedUsing = OnRep_BlowoutState, BlueprintReadOnly, Category = "Blowout")
	FZoneBlowoutState BlowoutState;

	UFUNCTION()
	void OnRep_BlowoutState();

private:
	float GetServerWorldTime() const;
	float GetPhaseDuration(EZoneBlowoutPhase Phase) const;
	void ScheduleNextPhase(float Duration);
	void ClearPhaseTimer();
	void PreloadPhaseSounds();
	void UpdatePhaseAudio();
	void StopPhaseAudio(float FadeOutDuration = 1.0f);

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> CachedWarningSound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> CachedActiveSound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> CachedAftermathSound;

	TSharedPtr<FStreamableHandle> AudioLoadHandle;
	FTimerHandle PhaseTimerHandle;
	TWeakObjectPtr<UAudioComponent> ActiveAudioComponent;
	EZoneBlowoutPhase LastAudioPhase = EZoneBlowoutPhase::Calm;
};
