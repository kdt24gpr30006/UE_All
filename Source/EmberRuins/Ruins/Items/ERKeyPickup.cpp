// EmberRuins - 鍵

#include "Ruins/Items/ERKeyPickup.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERInventoryComponent.h"

bool AERKeyPickup::TryCollect(AERPlayerCharacter* Player)
{
	if (KeyType == EERKeyType::None)
	{
		return false;
	}

	Player->GetInventory()->AddKey(KeyType);

	Player->ShowMessage(FText::FromString(FString::Printf(TEXT("%s の鍵を手に入れた"), *ERKeyDisplayName(KeyType))));
	ERSfx::Play(this, TEXT("SW_Pick"));
	return true;
}

bool AERKeyPickup::IsAlreadyCollected(const UERGameInstance* Progress) const
{
	return Progress->OwnedKeys.Contains(KeyType);
}
