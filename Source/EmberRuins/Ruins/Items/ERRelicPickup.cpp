// EmberRuins - 遺物

#include "Ruins/Items/ERRelicPickup.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERInventoryComponent.h"

bool AERRelicPickup::TryCollect(AERPlayerCharacter* Player)
{
	UERInventoryComponent* Inventory = Player->GetInventory();
	if (!Inventory->AddRelic(PickupId))
	{
		return false;
	}

	Player->ShowMessage(FText::FromString(FString::Printf(TEXT("遺物を手に入れた（%d / 3）"), Inventory->GetRelicCount())));
	return true;
}

bool AERRelicPickup::IsAlreadyCollected(const UERGameInstance* Progress) const
{
	return Progress->CollectedRelicIds.Contains(PickupId);
}
