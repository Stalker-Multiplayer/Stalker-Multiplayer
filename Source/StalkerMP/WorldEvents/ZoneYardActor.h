#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StalkerMP/WorldEvents/ZoneBlowoutTypes.h"
#include "ZoneYardActor.generated.h"

class AZoneHazardVolume;
class UZoneBlowoutComponent;

UCLASS(Blueprintable)
class STALKERMP_API AZoneYardActor : public AActor
{
	GENERATED_BODY()

public:
	AZoneYardActor();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Yard")
	TArray<TObjectPtr<AZoneHazardVolume>> VariantAHazards;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Yard")
	TArray<TObjectPtr<AZoneHazardVolume>> VariantBHazards;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_VariantIndex, Category = "Yard", meta = (ClampMin = "0", ClampMax = "1"))
	int32 VariantIndex = 0;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Yard")
	int32 GetActiveVariantIndex() const { return VariantIndex; }

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Yard")
	void SetActiveVariant(int32 NewVariantIndex);

	UFUNCTION(BlueprintImplementableEvent, Category = "Yard")
	void OnVariantChanged(int32 NewVariantIndex);

protected:
	UFUNCTION()
	void OnRep_VariantIndex();

private:
	void ApplyVariantToHazards();
	void HandleBlowoutPhaseChanged(const FZoneBlowoutState& State);

	TWeakObjectPtr<UZoneBlowoutComponent> BoundBlowoutComponent;
	FDelegateHandle PhaseChangedHandle;
	int32 LastProcessedEventNumber = 0;
};
