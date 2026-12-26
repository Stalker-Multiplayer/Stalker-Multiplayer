#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Components/ActorTestSpawner.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "StalkerMP/Items/BaseWeaponItem.h"
#include "StalkerMP/Items/WeaponTPPAnimation.h"
#include "StalkerMP/Pawns/DynamicMontageCache.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacterAnimation.h"

namespace
{
	struct FBaseWeaponItemTestAccessor : public ABaseWeaponItem
	{
		UWeaponTPPAnimation* GetTPPAnim() const { return GetTPPAnimation(); }
	};

	struct FWeaponTPPAnimationTestAccessor : public UWeaponTPPAnimation
	{
		EWeaponAnimState GetComputedAnimState() const { return AnimState; }
		FVector GetDefaultTranslation() const { return DefaultTranslation; }
		FRotator GetDefaultRotation() const { return DefaultRotation; }
		FVector GetHoldTranslation() const { return HoldTranslation; }
		FRotator GetHoldRotation() const { return HoldRotation; }
		FVector GetCurrentTranslation() const { return CurrentTranslation; }
		FRotator GetCurrentRotation() const { return CurrentRotation; }
	};

	struct FPlayerCharacterAnimationTestAccessor : public UPlayerCharacterAnimation
	{
		float GetComputedSpeed() const { return Speed; }
		float GetComputedRotation() const { return Rotation; }
		FRotator GetComputedAimRotation() const { return AimRotation; }
	};
}

TEST_CLASS_WITH_FLAGS(AnimationModernization, "StalkerMP.Animation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
{
	FActorTestSpawner Spawner;

	TEST_METHOD(DynamicMontageCacheReusesMontagePointers)
	{
		UAnimSequenceBase* ShootAnim = LoadObject<UAnimSequenceBase>(
			nullptr,
			TEXT("/Game/Items/Weapons/ak-74/Animations/Weapon/ak-74_weapon_shoot.ak-74_weapon_shoot"));
		UAnimSequenceBase* IdleAnim = LoadObject<UAnimSequenceBase>(
			nullptr,
			TEXT("/Game/Items/Weapons/ak-74/Animations/Weapon/ak-74_weapon_idle.ak-74_weapon_idle"));
		ASSERT_THAT(IsNotNull(ShootAnim));
		ASSERT_THAT(IsNotNull(IdleAnim));

		FDynamicMontageCache Cache;
		ASSERT_THAT(AreEqual(0, Cache.Num()));

		// Invalid inputs must not allocate or pollute the cache.
		ASSERT_THAT(IsNull(Cache.FindOrCreate(nullptr, FName("DefaultSlot"), 0.1f, 0.1f)));
		ASSERT_THAT(IsNull(Cache.FindOrCreate(ShootAnim, NAME_None, 0.1f, 0.1f)));
		ASSERT_THAT(AreEqual(0, Cache.Num()));

		// Identical parameters must return the exact same UAnimMontage* pointer.
		UAnimMontage* First = Cache.FindOrCreate(ShootAnim, FName("DefaultSlot"), 0.1f, 0.1f);
		UAnimMontage* Second = Cache.FindOrCreate(ShootAnim, FName("DefaultSlot"), 0.1f, 0.1f);
		ASSERT_THAT(IsNotNull(First));
		ASSERT_THAT(IsTrue(First == Second));
		ASSERT_THAT(AreEqual(1, Cache.Num()));

		// Signed-zero normalization must hit the same entry.
		UAnimMontage* ZeroPos = Cache.FindOrCreate(ShootAnim, FName("DefaultSlot"), 0.0f, 0.0f);
		UAnimMontage* ZeroNeg = Cache.FindOrCreate(ShootAnim, FName("DefaultSlot"), -0.0f, -0.0f);
		ASSERT_THAT(IsNotNull(ZeroPos));
		ASSERT_THAT(IsTrue(ZeroPos == ZeroNeg));
		ASSERT_THAT(IsTrue(ZeroPos != First));
		ASSERT_THAT(AreEqual(2, Cache.Num()));

		// Different slot name creates a distinct cached montage.
		UAnimMontage* DifferentSlot = Cache.FindOrCreate(ShootAnim, FName("StandingFireSlot"), 0.1f, 0.1f);
		ASSERT_THAT(IsNotNull(DifferentSlot));
		ASSERT_THAT(IsTrue(DifferentSlot != First));
		ASSERT_THAT(AreEqual(3, Cache.Num()));

		// Different sequence creates a distinct cached montage.
		UAnimMontage* DifferentSequence = Cache.FindOrCreate(IdleAnim, FName("DefaultSlot"), 0.1f, 0.1f);
		ASSERT_THAT(IsNotNull(DifferentSequence));
		ASSERT_THAT(IsTrue(DifferentSequence != First));
		ASSERT_THAT(AreEqual(4, Cache.Num()));

		Cache.Reset();
		ASSERT_THAT(AreEqual(0, Cache.Num()));
	}

	TEST_METHOD(WeaponTPPAnimationThreadSafeUpdateUsesSnapshot)
	{
		UClass* WeaponClass = LoadClass<ABaseWeaponItem>(
			nullptr,
			TEXT("/Game/Items/Weapons/ak-74/ak-74_WeaponItemBP.ak-74_WeaponItemBP_C"));
		ASSERT_THAT(IsNotNull(WeaponClass));

		ABaseWeaponItem& Weapon = Spawner.SpawnActor<ABaseWeaponItem>({}, WeaponClass);
		UWeaponTPPAnimation* TPPAnim = static_cast<const FBaseWeaponItemTestAccessor*>(&Weapon)->GetTPPAnim();
		ASSERT_THAT(IsNotNull(TPPAnim));
		const auto* Accessor = static_cast<const FWeaponTPPAnimationTestAccessor*>(TPPAnim);

		// Gather Hold snapshot on Game Thread, then mutate actor back to OnGround BEFORE worker-thread update.
		Weapon.SetAnimState(EWeaponAnimState::Hold);
		TPPAnim->NativeUpdateAnimation(0.016f);
		Weapon.SetAnimState(EWeaponAnimState::OnGround);

		// Worker-thread update must use the captured Hold snapshot without dereferencing Weapon.
		TPPAnim->NativeThreadSafeUpdateAnimation(0.016f);
		ASSERT_THAT(IsTrue(Accessor->GetComputedAnimState() == EWeaponAnimState::Hold));
		ASSERT_THAT(IsTrue(Accessor->GetCurrentTranslation().Equals(Accessor->GetHoldTranslation())));
		ASSERT_THAT(IsTrue(Accessor->GetCurrentRotation().Equals(Accessor->GetHoldRotation() + Accessor->GetDefaultRotation())));

		// Subsequent frame gathers OnGround and updates back to defaults.
		TPPAnim->NativeUpdateAnimation(0.016f);
		TPPAnim->NativeThreadSafeUpdateAnimation(0.016f);
		ASSERT_THAT(IsTrue(Accessor->GetComputedAnimState() == EWeaponAnimState::OnGround));
		ASSERT_THAT(IsTrue(Accessor->GetCurrentTranslation().Equals(Accessor->GetDefaultTranslation())));
		ASSERT_THAT(IsTrue(Accessor->GetCurrentRotation().Equals(Accessor->GetDefaultRotation())));
	}

	TEST_METHOD(PlayerCharacterAnimationThreadSafeUpdateUsesSnapshot)
	{
		UClass* CharacterClass = LoadClass<APlayerCharacter>(
			nullptr,
			TEXT("/Game/Pawns/PlayerCharacter/PlayerCharacterBP.PlayerCharacterBP_C"));
		ASSERT_THAT(IsNotNull(CharacterClass));

		APlayerCharacter& Character = Spawner.SpawnActor<APlayerCharacter>({}, CharacterClass);
		UPlayerCharacterAnimation* CharAnim = Cast<UPlayerCharacterAnimation>(Character.GetMesh()->GetAnimInstance());
		ASSERT_THAT(IsNotNull(CharAnim));
		const auto* Accessor = static_cast<const FPlayerCharacterAnimationTestAccessor*>(CharAnim);

		Character.SetActorRotation(FRotator::ZeroRotator);
		UCharacterMovementComponent* Movement = Character.GetCharacterMovement();
		ASSERT_THAT(IsNotNull(Movement));
		Movement->Velocity = FVector(0.0f, 300.0f, 0.0f);

		// Gather snapshot on Game Thread, then zero out velocity BEFORE worker-thread update.
		CharAnim->NativeUpdateAnimation(0.016f);
		Movement->Velocity = FVector::ZeroVector;

		// Worker-thread update must compute Speed=300 and Direction=+90 from the captured snapshot.
		CharAnim->NativeThreadSafeUpdateAnimation(0.016f);
		ASSERT_THAT(IsNear(300.0f, Accessor->GetComputedSpeed(), 0.5f));
		ASSERT_THAT(IsNear(90.0f, Accessor->GetComputedRotation(), 0.5f));
	}
};

#endif
