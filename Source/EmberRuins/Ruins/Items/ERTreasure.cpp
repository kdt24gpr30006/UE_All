// EmberRuins - 宝

#include "Ruins/Items/ERTreasure.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERInventoryComponent.h"
#include "Engine/World.h"

bool AERTreasure::TryCollect(AERPlayerCharacter* Player)
{
	const int32 Relics = Player->GetInventory()->GetRelicCount();
	if (Relics < RequiredRelics)
	{
		Player->ShowMessage(FText::FromString(
			FString::Printf(TEXT("遺物が足りない（%d / %d）"), Relics, RequiredRelics)));
		return false;
	}

	if (AERGameMode* GameMode = GetWorld()->GetAuthGameMode<AERGameMode>())
	{
		GameMode->NotifyTreasureTaken();
	}

	Player->ShowMessage(FText::FromString(TEXT("宝を手に入れた！ 入口へ戻れ")), 4.f);
	ERSfx::Play(this, TEXT("SW_Relic"), 1.2f);
	return true;
}
