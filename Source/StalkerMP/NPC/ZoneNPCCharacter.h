#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "ZoneNPCCharacter.generated.h"

class AController;
class UAbilitySystemComponent;
class UDamageType;
class UHealthComponent;
class USoundBase;
class UZoneHealthSet;

UCLASS(Blueprintable)
class STALKERMP_API AZoneNPCCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AZoneNPCCharacter();

	DECLARE_MULTICAST_DELEGATE_OneParam(FOnNPCDead, AZoneNPCCharacter*);
	FOnNPCDead OnNPCDead;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return AbilitySystem; }

	UFUNCTION(BlueprintPure, Category = "NPC")
	UHealthComponent* GetHealthComponent() const { return HealthComponent; }

	UFUNCTION(BlueprintPure, Category = "NPC")
	float GetHealth() const;

	UFUNCTION(BlueprintPure, Category = "NPC")
	float GetRadiation() const;

	UFUNCTION(BlueprintPure, Category = "NPC")
	float GetRadiationResistance() const;

	UFUNCTION(BlueprintPure, Category = "NPC")
	bool IsDead() const { return bIsDead; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC")
	TObjectPtr<UAbilitySystemComponent> AbilitySystem;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC")
	TObjectPtr<UZoneHealthSet> HealthSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC")
	TObjectPtr<UHealthComponent> HealthComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC", meta = (ClampMin = "1"))
	int32 InitialMaxHealth = 100;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC")
	FGameplayTagContainer InitialTags;

	UPROPERTY(ReplicatedUsing = OnRep_IsDead, BlueprintReadOnly, Category = "NPC")
	bool bIsDead = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Audio")
	TObjectPtr<USoundBase> HurtSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Audio")
	TObjectPtr<USoundBase> DeathSound;

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayHurtSound();

private:
	UFUNCTION()
	void HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
		AController* InstigatedBy, AActor* DamageCauser);

	UFUNCTION()
	void OnRep_IsDead();

	void Die(AController* InstigatedBy, AActor* DamageCauser);
	void ApplyDeathState();
};
