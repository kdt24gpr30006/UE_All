// EmberRuins - 槍の罠（一定の周期で床から飛び出す）

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERSpikeTrap.generated.h"

class UBoxComponent;
class UPointLightComponent;

/**
 * 待機 → 予兆（穂先が少し出て震える）→ 突き出し → 引っ込む、を繰り返す。
 * 突き出している間に範囲内にいると、ダメージを受けて弾かれる。
 */
UCLASS()
class AERSpikeTrap : public AActor
{
	GENERATED_BODY()

public:
	AERSpikeTrap();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trap", meta = (ClampMin = "0"))
	float Damage = 20.f;

	/** 引っ込んでいる秒数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trap", meta = (ClampMin = "0.1"))
	float IdleTime = 1.6f;

	/** 予兆の秒数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trap", meta = (ClampMin = "0.1"))
	float WarnTime = 0.6f;

	/** 突き出している秒数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trap", meta = (ClampMin = "0.1"))
	float OutTime = 0.8f;

	/** 周期のずれ（秒）。並べた罠を順番に動かすために使う */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trap", meta = (ClampMin = "0"))
	float PhaseOffset = 0.f;

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Zone;

	/** 槍をまとめて上下させる軸 */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Spears;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> WarnLight;

	bool bWasOut = false;
	bool bWasWarning = false;
	float Height = 0.f;
};
