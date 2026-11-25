// EmberRuins - 聖水の壺（体力を全回復する）

#pragma once

#include "CoreMinimal.h"
#include "Ruins/Items/ERPickupBase.h"
#include "ERHealPickup.generated.h"

UCLASS()
class AERHealPickup : public AERPickupBase
{
	GENERATED_BODY()

public:
	AERHealPickup();

protected:
	virtual bool TryCollect(AERPlayerCharacter* Player) override;
	virtual bool IsAlreadyCollected(const UERGameInstance* Progress) const override;
};
