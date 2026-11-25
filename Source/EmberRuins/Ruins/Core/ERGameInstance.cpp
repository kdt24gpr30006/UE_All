// EmberRuins - ゲームインスタンス

#include "Ruins/Core/ERGameInstance.h"

void UERGameInstance::ResetProgress()
{
	OwnedKeys.Empty();
	CollectedRelicIds.Empty();
	UsedPickupIds.Empty();
	OpenedDoorIds.Empty();
	LastSavePointId = NAME_None;
}
