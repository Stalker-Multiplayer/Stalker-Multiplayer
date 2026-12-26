#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Chaos/ChaosEngineInterface.h"
#include "ImpactFXConfig.generated.h"

class ATerrainPhysMaterialData;
class UMaterialInterface;
class UNiagaraSystem;
class USoundBase;
class UWorld;

UENUM(BlueprintType)
enum class EStalkerImpactSurfaceGroup : uint8
{
	Default,
	Concrete,
	Metal,
	Wood,
	Dirt,
	Flesh,
	Water,
	Glass
};

USTRUCT(BlueprintType)
struct STALKERMP_API FStalkerSurfaceImpactFX
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ImpactFX")
	TObjectPtr<UNiagaraSystem> NiagaraEffect;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ImpactFX")
	TObjectPtr<USoundBase> ImpactSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ImpactFX")
	TObjectPtr<UMaterialInterface> DecalMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ImpactFX")
	FVector DecalSize = FVector(8.0f, 8.0f, 8.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ImpactFX")
	float DecalLifeSpan = 20.0f;
};

/**
 * Central UE 5.9 Niagara/Audio/Decal surface impact configuration asset (DA_ImpactFXConfig).
 * Maps all 37 project EPhysicalSurface types into 7 curated surface groups + Default.
 */
UCLASS(BlueprintType)
class STALKERMP_API UStalkerImpactFXConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* DefaultAssetPath = TEXT("/Game/Items/Weapons/VFX/DA_ImpactFXConfig.DA_ImpactFXConfig");

	/** Loads and caches the project's DA_ImpactFXConfig asset. */
	static const UStalkerImpactFXConfig* Get();

	/** Maps any of the 37 project EPhysicalSurface values into one of the 7 impact groups (or Default). */
	static EStalkerImpactSurfaceGroup ResolveSurfaceGroup(EPhysicalSurface SurfaceType);

	/** Returns the surface impact entry for the given physical surface (falling back to DefaultImpact). */
	const FStalkerSurfaceImpactFX& GetImpactFXForSurface(EPhysicalSurface SurfaceType) const;

	/** Spawns Niagara burst, impact sound, and optional bullet-hole decal on clients. No-op on dedicated server. */
	static void SpawnImpactFX(UWorld* World, const FHitResult& HitResult, ATerrainPhysMaterialData* TerrainData = nullptr, bool bSpawnDecal = true);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ImpactFX")
	FStalkerSurfaceImpactFX DefaultImpact;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ImpactFX")
	FStalkerSurfaceImpactFX Concrete;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ImpactFX")
	FStalkerSurfaceImpactFX Metal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ImpactFX")
	FStalkerSurfaceImpactFX Wood;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ImpactFX")
	FStalkerSurfaceImpactFX Dirt;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ImpactFX")
	FStalkerSurfaceImpactFX Flesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ImpactFX")
	FStalkerSurfaceImpactFX Water;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ImpactFX")
	FStalkerSurfaceImpactFX Glass;
};
