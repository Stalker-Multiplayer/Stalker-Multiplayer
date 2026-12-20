#pragma once

#include "CoreMinimal.h"
#include "ActiveGameplayEffectHandle.h"
#include "GameFramework/Actor.h"
#include "ZoneHazardVolume.generated.h"

class UAbilitySystemComponent;
class UBoxComponent;
class UGameplayEffect;
class UPrimitiveComponent;
struct FHitResult;

UCLASS(Blueprintable)
class STALKERMP_API AZoneHazardVolume : public AActor
{
	GENERATED_BODY()

public:
	AZoneHazardVolume();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Hazard")
	void SetHazardActive(bool bNewActive);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Hazard")
	bool IsHazardActive() const { return bHazardActive; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Hazard")
	void OnHazardActiveChanged(bool bIsActive);

	UBoxComponent* GetHazardBounds() const { return HazardBounds; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hazard")
	TObjectPtr<UBoxComponent> HazardBounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard", ReplicatedUsing = OnRep_HazardActive)
	bool bHazardActive = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard")
	TSubclassOf<UGameplayEffect> HazardEffectClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard", meta = (ClampMin = "0.0"))
	float DamagePerTick = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard", meta = (ClampMin = "0.05"))
	float TickPeriod = 1.f;

	// Opt-in NavArea cost for known hazard zones so AI avoids them when a safer path exists.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard|Navigation")
	bool bAffectNavigation = false;

	UFUNCTION()
	void OnRep_HazardActive();

	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	virtual void OnHazardActivated();
	virtual void OnHazardDeactivated();
	virtual void HandleActorEnteredHazard(AActor* Actor);
	virtual void HandleActorExitedHazard(AActor* Actor);

private:
	void ApplyHazardToOverlappingActors();
	void ApplyHazardToActor(AActor* Actor);
	void RemoveHazardFromActor(AActor* Actor);
	void RemoveAllActiveEffects();

	TMap<TWeakObjectPtr<UAbilitySystemComponent>, FActiveGameplayEffectHandle> ActiveEffects;
};
