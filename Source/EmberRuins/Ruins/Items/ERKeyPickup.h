// EmberRuins - 鍵

#pragma once

#include "CoreMinimal.h"
#include "Ruins/Items/ERPickupBase.h"
#include "Ruins/Core/ERTypes.h"
#include "ERKeyPickup.generated.h"

UCLASS()
class AERKeyPickup : public AERPickupBase
{
	GENERATED_BODY()

public:
	/** この鍵の種類 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	EERKeyType KeyType = EERKeyType::Stone;

protected:
	virtual bool TryCollect(AERPlayerCharacter* Player) override;
	virtual bool IsAlreadyCollected(const UERGameInstance* Progress) const override;
};
