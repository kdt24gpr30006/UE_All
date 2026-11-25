// EmberRuins - 遺物

#pragma once

#include "CoreMinimal.h"
#include "Ruins/Items/ERPickupBase.h"
#include "ERRelicPickup.generated.h"

/** 取得すると遺物の数が増える。PickupId が遺物 ID になる（レベル内で重複させない） */
UCLASS()
class AERRelicPickup : public AERPickupBase
{
	GENERATED_BODY()

public:
	AERRelicPickup();

protected:
	virtual bool TryCollect(AERPlayerCharacter* Player) override;
	virtual bool IsAlreadyCollected(const UERGameInstance* Progress) const override;
};
