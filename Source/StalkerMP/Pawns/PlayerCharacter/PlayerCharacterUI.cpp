// Fill out your copyright notice in the Description page of Project Settings.

#include "PlayerCharacterUI.h"
#include "Components/ProgressBar.h"

#include "StalkerMP/Health/ZoneHealthSet.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/Pawns/PlayerCharacter/CrosshairWidget.h"


float UPlayerCharacterUI::GetHealthPercent()
{
	if (IsValid(PlayerCharacter))
	{
		// Owner-only attributes can arrive after this widget is created.
		const float Maximum = PlayerCharacter->GetMaxHealth();
		return Maximum > 0.f ? FMath::Clamp(PlayerCharacter->GetHealth() / Maximum, 0.f, 1.f) : 0.f;
	}

	return 0;
}

float UPlayerCharacterUI::GetHealth()
{
	if (IsValid(PlayerCharacter))
	{
		// The existing text binding rounds to whole numbers. Keep a living fraction visible.
		const float Health = PlayerCharacter->GetHealth();
		return Health > 0.f ? FMath::Max(1.f, Health) : 0.f;
	}

	return 0;
}

float UPlayerCharacterUI::GetRadiation()
{
	return IsValid(PlayerCharacter) ? PlayerCharacter->GetRadiation() : 0.f;
}

float UPlayerCharacterUI::GetRadiationPercent()
{
	if (IsValid(PlayerCharacter) && UZoneHealthSet::MaxRadiation > 0.f)
	{
		return FMath::Clamp(PlayerCharacter->GetRadiation() / UZoneHealthSet::MaxRadiation, 0.f, 1.f);
	}

	return 0.f;
}

float UPlayerCharacterUI::GetPainStrength()
{
	if (IsValid(PlayerCharacter))
	{
		return PlayerCharacter->GetPainStrength();
	}

	return 0;
}

int UPlayerCharacterUI::GetCurrentFireMode()
{
	if (IsValid(PlayerCharacter))
	{
		return PlayerCharacter->GetCurrentFireMode();
	}

	return 0;
}

int UPlayerCharacterUI::GetCurrentAmmo()
{
	if (IsValid(PlayerCharacter))
	{
		return PlayerCharacter->GetWeaponAmmo();
	}

	return 0;
}

int UPlayerCharacterUI::GetAmmoInInventory()
{
	if (IsValid(PlayerCharacter))
	{
		return PlayerCharacter->GetWeaponAmmoInInventory();
	}

	return 0;
}

void UPlayerCharacterUI::SetPlayerCharacter(APlayerCharacter* ThePlayerCharacter)
{
	PlayerCharacter = ThePlayerCharacter;
	if (UCrosshairWidget* Crosshair = GetCrosshairWidget())
	{
		Crosshair->SetPlayerCharacter(ThePlayerCharacter);
	}
}

void UPlayerCharacterUI::ShowItemUse(float Duration, float Elapsed)
{
	const bool bActive = Duration > 0.f && Elapsed < Duration;
	// The existing BP divides before branching and resets the bar in its active branch.
	SetIsDoingLongAction(bActive ? Duration : 1.f, bActive);
	if (bActive && ProgressBar_LongAction)
	{
		ProgressBar_LongAction->SetPercent(FMath::Clamp(Elapsed / Duration, 0.f, 1.f));
	}
}
