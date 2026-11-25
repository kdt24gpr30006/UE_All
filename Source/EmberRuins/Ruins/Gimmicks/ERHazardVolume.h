// EmberRuins - 罠（範囲内で継続ダメージ）

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERHazardVolume.generated.h"

class UBoxComponent;

/**
 * 範囲内にいるプレイヤーへ、毎秒ダメージを与え続ける（炎の罠など）。
 * 見た目（炎、煙など）は継承した BP で付ける。
 */
UCLASS()
class AERHazardVolume : public AActor
{
	GENERATED_BODY()

public:
	AERHazardVolume();

	/** 1 秒あたりのダメージ量 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard", meta = (ClampMin = "0"))
	float DamagePerSecond = 20.f;

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> Zone;

	float LogTimer = 0.f;
};
