// Fill out your copyright notice in the Description page of Project Settings.


#include "TerrainPhysMaterialData.h"

#include "Components/SphereComponent.h"
#include "Engine/Texture2D.h"
#include "Misc/App.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/TextureRenderTarget2D.h"
#include "TextureResource.h"
#include "UnrealClient.h"

// Sets default values
ATerrainPhysMaterialData::ATerrainPhysMaterialData()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.bRunOnAnyThread = false;

	EmptySphere = CreateDefaultSubobject<USphereComponent>(TEXT("EmptySphere"));
	EmptySphere->SetCollisionProfileName(TEXT("NoCollision"));
	EmptySphere->SetMobility(EComponentMobility::Static);
	EmptySphere->SetSphereRadius(0);
	EmptySphere->SetupAttachment(RootComponent);

#if WITH_EDITORONLY_DATA
	EmptySphere->bVisualizeComponent = true;
#endif
}

bool ATerrainPhysMaterialData::CanDrawTerrainMask() const
{
	return FApp::CanEverRender() && GetNetMode() != NM_DedicatedServer && IsValid(TerrainMask);
}

void ATerrainPhysMaterialData::SetTerrainMaskRenderTarget(UTextureRenderTarget2D* TheTerrainMaskRenderTarget)
{
	TerrainMaskRenderTarget = TheTerrainMaskRenderTarget;
	CachedMaskPixels.Empty();
	CachedMaskWidth = 0;
	CachedMaskHeight = 0;
}

TEnumAsByte<EPhysicalSurface> ATerrainPhysMaterialData::GetSurfaceAt(FHitResult HitResult)
{
	FVector2D UV;
	if (!IsValid(TerrainMaskRenderTarget) || GetNetMode() == NM_DedicatedServer
		|| !UGameplayStatics::FindCollisionUV(HitResult, 0, UV) || UV.ContainsNaN())
	{
		return EPhysicalSurface::SurfaceType_Default;
	}

	// Blueprint draws a static mask. Read it once per target, even if readback fails.
	if (CachedMaskWidth == 0)
	{
		FTextureRenderTargetResource* Resource = TerrainMaskRenderTarget->GameThread_GetRenderTargetResource();
		if (!Resource || TerrainMaskRenderTarget->SizeX <= 0 || TerrainMaskRenderTarget->SizeY <= 0)
		{
			return EPhysicalSurface::SurfaceType_Default;
		}

		CachedMaskWidth = TerrainMaskRenderTarget->SizeX;
		CachedMaskHeight = TerrainMaskRenderTarget->SizeY;
		if (!Resource->ReadPixels(CachedMaskPixels)
			|| CachedMaskPixels.Num() != static_cast<int64>(CachedMaskWidth) * CachedMaskHeight)
		{
			CachedMaskPixels.Empty();
		}
	}
	if (CachedMaskPixels.Num() == 0)
	{
		return EPhysicalSurface::SurfaceType_Default;
	}

	const int32 X = FMath::Clamp(FMath::FloorToInt(FMath::Clamp(UV.X, 0.0f, 1.0f) * CachedMaskWidth), 0, CachedMaskWidth - 1);
	const int32 Y = FMath::Clamp(FMath::FloorToInt(FMath::Clamp(UV.Y, 0.0f, 1.0f) * CachedMaskHeight), 0, CachedMaskHeight - 1);
	const FColor& Pixel = CachedMaskPixels[Y * CachedMaskWidth + X];

	// Preserve the original tie order, alpha before blue, green and red.
	if (Pixel.A >= Pixel.B && Pixel.A >= Pixel.G && Pixel.A >= Pixel.R)
	{
		return PhysSurface_Alpha;
	}
	if (Pixel.B >= Pixel.G && Pixel.B >= Pixel.R)
	{
		return PhysSurface_Blue;
	}
	if (Pixel.G >= Pixel.R)
	{
		return HitResult.Location.Z >= GreenThreshold ? PhysSurface_GreenPositive : PhysSurface_GreenNegative;
	}
	return PhysSurface_Red;
}
