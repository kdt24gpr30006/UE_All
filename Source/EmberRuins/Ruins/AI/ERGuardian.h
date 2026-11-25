// EmberRuins - 守護者（巡回し、プレイヤーを見つけたら追う）

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Ruins/Core/ERTypes.h"
#include "ERGuardian.generated.h"

/**
 * 遺跡を巡回する守護者。見た目は継承した BP でメッシュを設定する。
 * 行動の判断は AERGuardianController が行う。
 */
UCLASS()
class AERGuardian : public ACharacter
{
	GENERATED_BODY()

public:
	AERGuardian();

	/** 巡回点（レベル上のアクタを順に回る。空なら待機する） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	TArray<TObjectPtr<AActor>> PatrolPoints;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float PatrolSpeed = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float ChaseSpeed = 380.f;

	/** 接触した時のダメージ */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float ContactDamage = 25.f;

	/** 続けて接触ダメージを与える間隔（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float ContactCooldown = 1.0f;

	/** 見える距離 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float SightRange = 1200.f;

	/** 視野の半角（度） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float SightHalfAngle = 60.f;

	/** この距離以内なら、視野の外でも気づく */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float NoticeRadius = 250.f;

	/** 見失ってから、探索を諦めて巡回へ戻るまでの時間（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float SearchTime = 4.f;

	/** 状態が変わった時（見た目や効果音の追加用） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Guardian")
	void OnStateChangedBP(EERGuardianState NewState);

	/** 移動速度を状態に合わせて切り替える */
	void SetChasing(bool bChasing);

	virtual void Tick(float DeltaSeconds) override;

protected:
	/** 追跡中だけ赤く光る目 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<class UPointLightComponent> EyeLight;

private:
	bool bWasChasing = false;
	FTimerHandle HitStopTimer;
	float NextContactTime = 0.f;
};
