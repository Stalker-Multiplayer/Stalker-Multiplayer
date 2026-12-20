#include "PlayerFlashlight.h"

#include "Components/MaterialBillboardComponent.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

void PlayerFlashlight::Configure(USpotLightComponent& Beam, UMaterialBillboardComponent& Glow)
{
	// Start in front of the head, which casts shadows even in first person.
	Beam.SetRelativeLocation(FVector(20.f, 0.f, 4.f));
	Beam.SetMobility(EComponentMobility::Movable);
	Beam.bUseInverseSquaredFalloff = false;
	Beam.LightFalloffExponent = 4.f;
	Beam.IntensityUnits = ELightUnits::Unitless;
	Beam.Intensity = 5.f;
	Beam.LightColor = FColor(230, 240, 255);
	Beam.AttenuationRadius = 2800.f;
	Beam.InnerConeAngle = 8.f;
	Beam.OuterConeAngle = 24.f;
	// The beam is attached to the character's head. Casting shadows makes the
	// player's own body intermittently appear in the flashlight cone while moving.
	// FPS flashlights commonly disable shadow casting to avoid this self-shadowing.
	Beam.CastShadows = false;
	Beam.MaxDrawDistance = 10000.f;
	Beam.MaxDistanceFadeRange = 2000.f;
	Beam.SetVisibility(false);

	Glow.SetupAttachment(&Beam);
	Glow.SetRelativeLocation(FVector(-6.f, 0.f, 0.f));
	Glow.SetOwnerNoSee(true);
	Glow.SetVisibility(false);
	if (!IsRunningDedicatedServer())
	{
		static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowMaterial(
			TEXT("/Game/Levels/StalkerLevels/Materials/glow/glow_torch_r2_Mat.glow_torch_r2_Mat"));
		if (GlowMaterial.Succeeded())
		{
			Glow.AddElement(GlowMaterial.Object, nullptr, false, 12.f, 12.f, nullptr);
		}
	}
}

void PlayerFlashlight::SetVisible(USpotLightComponent& Beam, const APawn& Pawn, bool bVisible)
{
	if (Pawn.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (bVisible && !Pawn.IsLocallyControlled())
	{
		// Replication can enable the light before the first tick has updated the cached rotation.
		Beam.SetWorldRotation(Pawn.GetController() ? Pawn.GetControlRotation() : Pawn.GetBaseAimRotation());
	}
	else
	{
		Beam.SetRelativeRotation(FRotator::ZeroRotator);
	}
	Beam.SetVisibility(bVisible, true);
}

void PlayerFlashlight::UpdateRemoteRotation(USpotLightComponent& Beam, const APawn& Pawn, const FRotator& LookRotation)
{
	// Only the local player's camera is rotated by the camera manager.
	if (Pawn.GetNetMode() != NM_DedicatedServer && !Pawn.IsLocallyControlled())
	{
		Beam.SetWorldRotation(LookRotation);
	}
}
