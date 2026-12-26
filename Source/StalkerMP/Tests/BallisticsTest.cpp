#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Components/ActorTestSpawner.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "StalkerMP/Items/BulletProjectile.h"
#include "StalkerMP/Items/ImpactFXConfig.h"

TEST_CLASS_WITH_FLAGS(BallisticsImpactFXTest, "StalkerMP.Ballistics", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
{
	FActorTestSpawner Spawner;

	TEST_METHOD(ImpactFXConfigLoadsAndResolvesAllSurfaceGroups)
	{
		const UStalkerImpactFXConfig* Config = UStalkerImpactFXConfig::Get();
		ASSERT_THAT(IsNotNull(Config, TEXT("DA_ImpactFXConfig should load")));

		const EPhysicalSurface SurfacesToCheck[] = {
			SurfaceType_Default,
			SurfaceType2,  // Concrete
			SurfaceType16, // Metal
			SurfaceType6,  // Wood
			SurfaceType3,  // Dirt
			SurfaceType8,  // Flesh
			SurfaceType5,  // Water
			SurfaceType7,  // Glass
			SurfaceType37, // Terrain (falls back to Default when no TerrainData)
		};

		for (EPhysicalSurface Surface : SurfacesToCheck)
		{
			const FStalkerSurfaceImpactFX& FX = Config->GetImpactFXForSurface(Surface);
			ASSERT_THAT(IsNotNull(FX.NiagaraEffect.Get(), TEXT("NiagaraEffect must be assigned")));
			ASSERT_THAT(IsNotNull(FX.ImpactSound.Get(), TEXT("ImpactSound must be assigned")));
		}

		ASSERT_THAT(AreEqual(EStalkerImpactSurfaceGroup::Concrete, UStalkerImpactFXConfig::ResolveSurfaceGroup(SurfaceType1)));
		ASSERT_THAT(AreEqual(EStalkerImpactSurfaceGroup::Concrete, UStalkerImpactFXConfig::ResolveSurfaceGroup(SurfaceType2)));
		ASSERT_THAT(AreEqual(EStalkerImpactSurfaceGroup::Metal, UStalkerImpactFXConfig::ResolveSurfaceGroup(SurfaceType16)));
		ASSERT_THAT(AreEqual(EStalkerImpactSurfaceGroup::Wood, UStalkerImpactFXConfig::ResolveSurfaceGroup(SurfaceType6)));
		ASSERT_THAT(AreEqual(EStalkerImpactSurfaceGroup::Dirt, UStalkerImpactFXConfig::ResolveSurfaceGroup(SurfaceType9)));
		ASSERT_THAT(AreEqual(EStalkerImpactSurfaceGroup::Flesh, UStalkerImpactFXConfig::ResolveSurfaceGroup(SurfaceType8)));
		ASSERT_THAT(AreEqual(EStalkerImpactSurfaceGroup::Water, UStalkerImpactFXConfig::ResolveSurfaceGroup(SurfaceType5)));
		ASSERT_THAT(AreEqual(EStalkerImpactSurfaceGroup::Glass, UStalkerImpactFXConfig::ResolveSurfaceGroup(SurfaceType7)));
	}

	TEST_METHOD(BulletProjectileInitializesSpeedAndLifeSpan)
	{
		ABulletProjectile& Projectile = Spawner.SpawnActor<ABulletProjectile>();
		ASSERT_THAT(IsNotNull(Projectile.GetCollisionComponent()));
		ASSERT_THAT(IsNotNull(Projectile.GetProjectileMovement()));
		ASSERT_THAT(IsTrue(Projectile.GetCollisionComponent()->bReturnMaterialOnMove));

		Projectile.InitializeProjectile(nullptr, 42, 7500.0f, 2.5f, nullptr);

		ASSERT_THAT(IsNear(7500.0f, Projectile.GetProjectileMovement()->InitialSpeed, 0.1f));
		ASSERT_THAT(IsNear(7500.0, Projectile.GetProjectileMovement()->Velocity.Size(), 1.0));
		ASSERT_THAT(IsNear(2.5f, Projectile.GetLifeSpan(), 0.1f));
	}

	TEST_METHOD(BulletProjectileDeferredSpawnPreservesAimDirectionWithoutDoubleRotation)
	{
		UWorld& World = Spawner.GetWorld();
		const FRotator AimRotations[] = {
			FRotator(0.0f, 90.0f, 0.0f),
			FRotator(15.0f, 135.0f, 0.0f),
			FRotator(-20.0f, -110.0f, 0.0f),
		};

		for (const FRotator& AimRotation : AimRotations)
		{
			const FTransform SpawnTransform(AimRotation, FVector(100.0f, 200.0f, 300.0f), FVector::OneVector);
			ABulletProjectile* Projectile = World.SpawnActorDeferred<ABulletProjectile>(
				ABulletProjectile::StaticClass(),
				SpawnTransform,
				nullptr,
				nullptr,
				ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

			ASSERT_THAT(IsNotNull(Projectile));
			Projectile->InitializeProjectile(nullptr, 1, 55000.0f, 2.0f, nullptr);
			Projectile->FinishSpawning(SpawnTransform);

			const FVector ExpectedDir = AimRotation.Vector().GetSafeNormal();
			const FVector ActualDir = Projectile->GetProjectileMovement()->Velocity.GetSafeNormal();
			ASSERT_THAT(IsTrue(ActualDir.Equals(ExpectedDir, 0.001),
				FString::Printf(TEXT("Expected velocity dir %s, got %s for aim %s"),
					*ExpectedDir.ToString(), *ActualDir.ToString(), *AimRotation.ToString())));
			ASSERT_THAT(IsNear(55000.0, Projectile->GetProjectileMovement()->Velocity.Size(), 1.0));
		}
	}
};

#endif
