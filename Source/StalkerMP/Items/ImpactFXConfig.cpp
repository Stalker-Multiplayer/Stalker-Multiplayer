#include "ImpactFXConfig.h"

#include "StalkerMP/Levels/TerrainPhysMaterialData.h"

#include "Components/DecalComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Sound/SoundBase.h"

const UStalkerImpactFXConfig* UStalkerImpactFXConfig::Get()
{
	static TWeakObjectPtr<const UStalkerImpactFXConfig> CachedConfig;
	if (!CachedConfig.IsValid())
	{
		CachedConfig = LoadObject<UStalkerImpactFXConfig>(nullptr, DefaultAssetPath);
	}
	return CachedConfig.Get();
}

EStalkerImpactSurfaceGroup UStalkerImpactFXConfig::ResolveSurfaceGroup(EPhysicalSurface SurfaceType)
{
	switch (SurfaceType)
	{
	// Asphalt, Concrete, Rock, Gravel, Ceramic, Brick, Limestone
	case SurfaceType1:
	case SurfaceType2:
	case SurfaceType17:
	case SurfaceType18:
	case SurfaceType19:
	case SurfaceType23:
	case SurfaceType26:
		return EStalkerImpactSurfaceGroup::Concrete;

	// Electrical, MetalDull, Metal, CarbonFibre
	case SurfaceType13:
	case SurfaceType15:
	case SurfaceType16:
	case SurfaceType20:
		return EStalkerImpactSurfaceGroup::Metal;

	// Wood, Fabric, Plastic, Rubber, Paper, Polystyrene, Leather, Bark
	case SurfaceType6:
	case SurfaceType10:
	case SurfaceType11:
	case SurfaceType14:
	case SurfaceType21:
	case SurfaceType32:
	case SurfaceType34:
	case SurfaceType35:
		return EStalkerImpactSurfaceGroup::Wood;

	// Dirt, Mud, Grass, Vegetation, Snow, Powder, Sand, Soil, Dirt2
	case SurfaceType3:
	case SurfaceType4:
	case SurfaceType9:
	case SurfaceType12:
	case SurfaceType24:
	case SurfaceType27:
	case SurfaceType28:
	case SurfaceType29:
	case SurfaceType33:
		return EStalkerImpactSurfaceGroup::Dirt;

	// Flesh
	case SurfaceType8:
		return EStalkerImpactSurfaceGroup::Flesh;

	// Water, Oil, Lava, Acid
	case SurfaceType5:
	case SurfaceType30:
	case SurfaceType31:
	case SurfaceType36:
		return EStalkerImpactSurfaceGroup::Water;

	// Glass, EnergyShield, Ice
	case SurfaceType7:
	case SurfaceType22:
	case SurfaceType25:
		return EStalkerImpactSurfaceGroup::Glass;

	default:
		return EStalkerImpactSurfaceGroup::Default;
	}
}

const FStalkerSurfaceImpactFX& UStalkerImpactFXConfig::GetImpactFXForSurface(EPhysicalSurface SurfaceType) const
{
	switch (ResolveSurfaceGroup(SurfaceType))
	{
	case EStalkerImpactSurfaceGroup::Concrete:
		return Concrete;
	case EStalkerImpactSurfaceGroup::Metal:
		return Metal;
	case EStalkerImpactSurfaceGroup::Wood:
		return Wood;
	case EStalkerImpactSurfaceGroup::Dirt:
		return Dirt;
	case EStalkerImpactSurfaceGroup::Flesh:
		return Flesh;
	case EStalkerImpactSurfaceGroup::Water:
		return Water;
	case EStalkerImpactSurfaceGroup::Glass:
		return Glass;
	default:
		return DefaultImpact;
	}
}

void UStalkerImpactFXConfig::SpawnImpactFX(UWorld* World, const FHitResult& HitResult, ATerrainPhysMaterialData* TerrainData, bool bSpawnDecal)
{
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const UStalkerImpactFXConfig* Config = Get();
	if (!Config)
	{
		return;
	}

	EPhysicalSurface Surface = UPhysicalMaterial::DetermineSurfaceType(HitResult.PhysMaterial.Get());
	// SurfaceType37 is Terrain; resolve the painted terrain mask layer when available.
	if (Surface == SurfaceType37 && IsValid(TerrainData))
	{
		Surface = TerrainData->GetSurfaceAt(HitResult);
	}

	const FStalkerSurfaceImpactFX& FX = Config->GetImpactFXForSurface(Surface);

	if (FX.NiagaraEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			World,
			FX.NiagaraEffect,
			HitResult.ImpactPoint,
			HitResult.ImpactNormal.Rotation(),
			FVector::OneVector,
			true,
			true,
			ENCPoolMethod::AutoRelease);
	}

	if (FX.ImpactSound)
	{
		UGameplayStatics::PlaySoundAtLocation(World, FX.ImpactSound, HitResult.ImpactPoint);
	}

	if (bSpawnDecal && FX.DecalMaterial && HitResult.Component.IsValid())
	{
		FRotator DecalRotation = (-HitResult.ImpactNormal).Rotation();
		DecalRotation.Roll = FMath::FRandRange(0.0f, 360.0f);
		UGameplayStatics::SpawnDecalAttached(
			FX.DecalMaterial,
			FX.DecalSize,
			HitResult.Component.Get(),
			HitResult.BoneName,
			HitResult.ImpactPoint,
			DecalRotation,
			EAttachLocation::KeepWorldPosition,
			FX.DecalLifeSpan);
	}
}
