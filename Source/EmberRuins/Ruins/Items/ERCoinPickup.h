// EmberRuins - 古代の金貨（寄り道で集める財宝。クリア時の評価に加わる）

#pragma once

#include "CoreMinimal.h"
#include "Ruins/Items/ERPickupBase.h"
#include "ERCoinPickup.generated.h"

UCLASS()
class AERCoinPickup : public AERPickupBase
{
	GENERATED_BODY()

public:
	AERCoinPickup();

protected:
	virtual bool TryCollect(AERPlayerCharacter* Player) override;
	virtual bool IsAlreadyCollected(const UERGameInstance* Progress) const override;
};
