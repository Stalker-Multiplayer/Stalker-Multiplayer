#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
class APlayerController;

namespace HealthSmokeTest
{
	void OnPlayerEntered(APlayerController& Player, int32 PlayerCount);
}
#endif
