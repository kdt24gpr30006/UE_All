// EmberRuins - 水場（範囲内のプレイヤーの移動を遅くする）

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERWaterVolume.generated.h"

class UBoxComponent;

UCLASS()
class AERWaterVolume : public AActor
{
	GENERATED_BODY()

public:
	AERWaterVolume();

	/** 水中での移動速度の倍率 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Water", meta = (ClampMin = "0.1", ClampMax = "1"))
	float SpeedMultiplier = 0.45f;

	/** 水中での守護者の移動速度の倍率 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Water", meta = (ClampMin = "0.1", ClampMax = "1"))
	float GuardianSpeedMultiplier = 0.65f;

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> Zone;

	bool bPlayerInside = false;
	TSet<TWeakObjectPtr<class AERGuardian>> GuardiansInside;
};
