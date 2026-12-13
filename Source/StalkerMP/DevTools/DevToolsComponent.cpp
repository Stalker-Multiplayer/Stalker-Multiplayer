#include "DevToolsComponent.h"

#include "TestMenuUI.h"
#include "StalkerMP/GameModes/BaseGameMode.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/Levels/WeatherActor.h"
#include "StalkerMP/StalkerMP.h"
#include "Components/InputComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

bool UDevToolsComponent::CanUse(APlayerController* Player)
{
#if UE_BUILD_SHIPPING
	return false;
#else
	return IsValid(Player) && Player->HasAuthority() && Player->GetNetMode() == NM_DedicatedServer
		&& FParse::Param(FCommandLine::Get(), TEXT("DevTools"))
		&& Player->GetPlayerNetworkAddress() == TEXT("127.0.0.1");
#endif
}

void UDevToolsComponent::GrantTo(APlayerController* Player)
{
	if (CanUse(Player) && !Player->FindComponentByClass<UDevToolsComponent>())
	{
		UDevToolsComponent* Tools = NewObject<UDevToolsComponent>(Player);
		Tools->SetIsReplicated(true);
		Tools->RegisterComponent();
		UE_LOG(LogStalkerPlayer, Log, TEXT("DevTools granted to %s"), *Player->GetName());
	}
}

void UDevToolsComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_Client)
	{
		BindInput(GetOwner()->InputComponent);
	}
}

void UDevToolsComponent::BindInput(UInputComponent* Input)
{
	if (Input && BoundInput.Get() != Input)
	{
		BoundInput = Input;
		Input->BindKey(EKeys::P, IE_Pressed, this, &UDevToolsComponent::ToggleMenu);
		UE_LOG(LogStalkerPlayer, Log, TEXT("DevTools ready on P"));
	}
}

void UDevToolsComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Menu)
	{
		Menu->RemoveFromParent();
		Menu = nullptr;
	}
	Super::EndPlay(Reason);
}

bool UDevToolsComponent::IsMenuVisible() const
{
	return Menu && Menu->GetVisibility() == ESlateVisibility::Visible;
}

void UDevToolsComponent::HideMenu()
{
	if (IsMenuVisible())
	{
		Menu->SetVisibility(ESlateVisibility::Collapsed);
		CastChecked<ABasePlayerController>(GetOwner())->UpdateMouseControl();
	}
}

void UDevToolsComponent::ToggleMenu()
{
	if (IsMenuVisible())
	{
		HideMenu();
		return;
	}

	ABasePlayerController* PC = CastChecked<ABasePlayerController>(GetOwner());
	if (!Menu)
	{
		UClass* Class = LoadClass<UTestMenuUI>(nullptr, TEXT("/Game/GameModes/Test/UI/TestMenuUIBP.TestMenuUIBP_C"));
		Menu = Class ? CreateWidget<UTestMenuUI>(PC, Class) : nullptr;
		if (!Menu) { return; }
		Menu->SetTools(this);
		Menu->AddToViewport(25);
		for (TActorIterator<AWeatherActor> It(GetWorld()); It; ++It)
		{
			Menu->SetNormalWeatherTypes(It->GetNormalWeatherTypes());
			Menu->SetSpecialWeatherTypes(It->GetSpecialWeathersTypes());
			break;
		}
	}
	Menu->SetVisibility(ESlateVisibility::Visible);
	PC->UpdateMouseControl();
	UE_LOG(LogStalkerPlayer, Log, TEXT("DevTools menu opened"));
}

void UDevToolsComponent::Server_Respawn_Implementation(FTransform Camera, bool bSpectator)
{
	ABasePlayerController* PC = Cast<ABasePlayerController>(GetOwner());
	ABaseGameMode* Mode = GetWorld()->GetAuthGameMode<ABaseGameMode>();
	if (!Mode || !CanUse(PC) || Camera.ContainsNaN()) { return; }

	// Only the server selects a pawn class. Keep the existing pawn if spawning fails.
	UClass* Class = bSpectator ? LoadClass<APawn>(nullptr, TEXT("/Game/Pawns/Spectator/SpectatorBP.SpectatorBP_C"))
		: Mode->GetDefaultPawnClassForController(PC);
	APawn* Previous = PC->GetPawn();
	if (Mode->RespawnAsPawn(PC, Class, Camera, true, false) && IsValid(Previous))
	{
		Previous->Destroy();
	}
}

AWeatherActor* UDevToolsComponent::GetAuthorizedWeather() const
{
	if (!CanUse(Cast<APlayerController>(GetOwner()))) { return nullptr; }
	return Cast<AWeatherActor>(UGameplayStatics::GetActorOfClass(this, AWeatherActor::StaticClass()));
}

void UDevToolsComponent::Server_ChangeTime_Implementation(FTimecode Time, int32 Seconds, bool bRelative)
{
	if (AWeatherActor* Weather = GetAuthorizedWeather())
	{
		Seconds = FMath::Clamp(Seconds, 0, 86400);
		if (bRelative) { Weather->AddTime(Time, Seconds); }
		else { Weather->SetTimeOfDay(Time, Seconds, false); }
	}
}

void UDevToolsComponent::Server_SetAllowedWeathers_Implementation(const TArray<FString>& Types)
{
	if (AWeatherActor* Weather = GetAuthorizedWeather())
	{
		Weather->SetAllowedWeathers(Types);
	}
}

void UDevToolsComponent::Server_OverrideWeather_Implementation(const FString& Type, FTimecode Start,
	FTimecode FullStart, FTimecode FullEnd, FTimecode End, bool bSpecial)
{
	AWeatherActor* Weather = GetAuthorizedWeather();
	if (!Weather) { return; }
	if (bSpecial && Weather->GetSpecialWeathersTypes().Contains(Type))
	{
		Weather->OverrideWeatherSpecial(Type, Start, FullStart, FullEnd, End);
	}
	else if (!bSpecial && Weather->GetNormalWeatherTypes().Contains(Type))
	{
		Weather->OverrideWeatherNormal({Type, Type}, Start, {FullStart, FullEnd}, End, true);
	}
}
