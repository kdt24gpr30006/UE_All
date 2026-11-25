// EmberRuins - 宝（取得すると崩壊フェーズが始まる）

#pragma once

#include "CoreMinimal.h"
#include "Ruins/Items/ERPickupBase.h"
#include "ERTreasure.generated.h"

UCLASS()
class AERTreasure : public AERPickupBase
{
	GENERATED_BODY()

public:
	/** 宝を取るために必要な遺物の数（M5 までは 0 のままでよい） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup", meta = (ClampMin = "0"))
	int32 RequiredRelics = 0;

protected:
	virtual bool TryCollect(AERPlayerCharacter* Player) override;
};
