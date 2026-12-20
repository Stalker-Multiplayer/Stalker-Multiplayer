#pragma once

class APlayerController;
class AWeatherActor;
class UWorld;

namespace ZatonBenchmark
{
#if UE_BUILD_DEVELOPMENT && !WITH_EDITOR && !UE_SERVER
	bool IsEnabled(const UWorld* World);
	bool IsVisualShot();
	void Start(APlayerController& Player, AWeatherActor* Weather);
#else
	inline bool IsEnabled(const UWorld*) { return false; }
	inline bool IsVisualShot() { return false; }
	inline void Start(APlayerController&, AWeatherActor*) {}
#endif
}
