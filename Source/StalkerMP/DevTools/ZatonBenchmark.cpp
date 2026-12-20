#include "ZatonBenchmark.h"

#if UE_BUILD_DEVELOPMENT && !WITH_EDITOR && !UE_SERVER

#include "StalkerMP/Levels/WeatherActor.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/Package.h"

namespace ZatonBenchmark
{
	bool IsEnabled(const UWorld* World)
	{
		return FParse::Param(FCommandLine::Get(), TEXT("ZatonBenchmark"))
			&& FParse::Param(FCommandLine::Get(), TEXT("PreviewMap"))
			&& World && World->GetNetMode() == NM_Standalone
			&& World->GetPackage()->GetName() == TEXT("/Game/Levels/StalkerLevels/Level_Zaton/Zaton");
	}

	bool IsVisualShot()
	{
		return FParse::Param(FCommandLine::Get(), TEXT("VisualShot"));
	}

	// v2: settle before sampling each fixed view. Save PNGs outside all capture windows.
	constexpr int32 WarmUp = 5;
	constexpr int32 Soak = 5;
	constexpr int32 FlightDuration = 12;
	constexpr int32 PanoramaStart = 1 + WarmUp * 2; // Initial setup, then camera warm-up
	constexpr int32 PanoramaEnd = PanoramaStart + Soak;
	constexpr int32 FlightStart = PanoramaEnd + 3;
	constexpr int32 FlightEnd = FlightStart + FlightDuration;
	constexpr int32 InteriorCut = FlightEnd + 3;
	constexpr int32 InteriorStart = InteriorCut + WarmUp;
	constexpr int32 InteriorEnd = InteriorStart + Soak;
	constexpr int32 Finish = InteriorEnd + 3;

	static void PositionCamera(APlayerController& Player, double Elapsed, bool bVisualShot)
	{
		const FVector Panorama(0, 0, 9000);
		const FVector End(42000, 11250, 4400);
		const FVector Interior(11193, -18150, 10);
		const FVector SkadovskExterior(9000, -22500, 1200);
		const FVector SkadovskHall(12200, -18300, -600);
		const float Alpha = FMath::Clamp(float((Elapsed - FlightStart) / FlightDuration), 0.f, 1.f);
		const bool bInside = Elapsed >= InteriorCut;
		if (bVisualShot)
		{
			const bool bExterior = Elapsed >= FlightStart && Elapsed < InteriorCut;
			Player.GetPawn()->SetActorLocation(bInside ? SkadovskHall : (bExterior ? SkadovskExterior : Panorama));
			Player.SetControlRotation(bInside ? FRotator(-2, 0, 0)
				: (bExterior ? FRotator(-10, 49, 0) : FRotator(-14, 15, 0)));
			return;
		}
		Player.GetPawn()->SetActorLocation(bInside ? Interior : Panorama + (End - Panorama) * Alpha);
		Player.SetControlRotation(bInside ? FRotator(-6, -85, 0) : FRotator(-14, 15, 0));
	}

	void Start(APlayerController& Player, AWeatherActor* Weather)
	{
		if (!IsEnabled(Player.GetWorld()) || !Player.IsLocalController() || !Player.GetPawn())
		{
			return;
		}

		UE_LOG(LogTemp, Display, TEXT("ZatonBenchmark v2 started"));
		const bool bVisualShot = IsVisualShot();
		FWorldDelegates::OnWorldPreActorTick.AddWeakLambda(&Player,
			[&Player, Sky = TWeakObjectPtr<AWeatherActor>(Weather), bVisualShot, Elapsed = 0., Last = -1]
			(UWorld* World, ELevelTick, float DeltaSeconds) mutable
		{
			if (World != Player.GetWorld() || !Player.GetPawn() || Last >= Finish)
			{
				return;
			}
			Elapsed += DeltaSeconds;
			PositionCamera(Player, Elapsed, bVisualShot);
			const int32 Second = int32(Elapsed);
			if (Second == Last)
			{
				return;
			}
			Last = Second;
			switch (Second)
			{
			case 1:
				Player.FOV(90.f);
				if (Sky.IsValid())
				{
					Sky->SetTimeOfDay(FTimecode(12, 0, 0, 0, false), 0, false);
				}
				for (const TCHAR* Name : { TEXT("r.DefaultFeature.AutoExposure"), TEXT("r.ScreenPercentage"),
					TEXT("r.VSync"), TEXT("t.MaxFPS"), TEXT("r.AntiAliasingMethod"), TEXT("r.Nanite"),
					TEXT("r.DistanceCullToSphereEdge"), TEXT("r.HZBOcclusion") })
				{
					Player.ConsoleCommand(Name, true);
				}
				break;
			case PanoramaEnd + 1: case FlightEnd + 1: case InteriorEnd + 1:
				if (Sky.IsValid())
				{
					UE_LOG(LogTemp, Display, TEXT("ZatonBenchmark shot=%d time=%d weather=%s position=%s"),
						Second, Sky->GetCurrentTime(), *Sky->GetCurrentWeatherType(),
						*Player.GetPawn()->GetActorLocation().ToString());
				}
				Player.ConsoleCommand(TEXT("shot"), true);
				break;
			case PanoramaStart: case FlightStart: case InteriorStart:
				Player.ConsoleCommand(TEXT("csvprofile start"), true);
				break;
			case PanoramaEnd: case FlightEnd: case InteriorEnd:
				Player.ConsoleCommand(TEXT("csvprofile stop"), true);
				break;
			default:
				if (Second >= Finish)
				{
					UE_LOG(LogTemp, Display, TEXT("ZatonBenchmark v2 finished"));
					Player.ConsoleCommand(TEXT("quit"), true);
				}
			}
		});
	}
}
#endif
