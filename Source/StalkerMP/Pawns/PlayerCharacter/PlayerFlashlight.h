#pragma once

#include "CoreMinimal.h"

class APawn;
class UMaterialBillboardComponent;
class USpotLightComponent;

namespace PlayerFlashlight
{
	// Called from the pawn constructor. Both default subobjects stay on the pawn for Blueprint compatibility.
	void Configure(USpotLightComponent& Beam, UMaterialBillboardComponent& Glow);
	void SetVisible(USpotLightComponent& Beam, const APawn& Pawn, bool bVisible);
	void UpdateRemoteRotation(USpotLightComponent& Beam, const APawn& Pawn, const FRotator& LookRotation);
}
