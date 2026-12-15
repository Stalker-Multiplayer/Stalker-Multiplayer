#include "BaseGameSession.h"

#include "StalkerMP/StalkerMPGameInstance.h"

void ABaseGameSession::RegisterServer()
{
	if (UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>())
	{
		MaxPlayers = Settings->GetServerMaxPlayers();
	}
	Super::RegisterServer();
}
