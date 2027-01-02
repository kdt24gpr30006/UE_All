// EmberRuins - 守護者（巡回し、プレイヤーを見つけたら追う）

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Ruins/Core/ERTypes.h"
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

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
	float ChaseSpeed = 580.f;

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

	/** 水場から呼ばれる。Multiplier が 1 未満なら遅くし、1 で解除する */
	void SetWaterSlow(const AActor* Source, float Multiplier);

	/** 水中で体が沈んで見える深さ（見た目だけ） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float WaterSinkDepth = 35.f;

	/** 攻撃を当てた直後の硬直中か（プレイヤーが逃げるための間） */
	bool IsRecovering() const;

	/** 剣を振りかぶっている間か */
	bool IsAttacking() const { return AttackTime >= 0.f; }

	/** 振りかぶってから斬るまでの秒数（この間に離れれば避けられる） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian", meta = (ClampMin = "0.05"))
	float WindupTime = 0.4f;

	/** 攻撃を当てた後に止まる秒数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian", meta = (ClampMin = "0"))
	float RecoverTime = 0.8f;

	/** 視野の端の遠い相手に気づくまでの秒数（近いほど速い） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian", meta = (ClampMin = "0.1"))
	float NoticeTime = 1.3f;

	/** 移動速度を状態に合わせて切り替える */
	void SetChasing(bool bChasing);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	/** 石像兵の見た目（/Game/EmberRuins/Meshes の SM_Guard_ 系）。歩行アニメは Tick で手足の角度を動かして付ける */
	UPROPERTY()
	TObjectPtr<USceneComponent> Rig;
	UPROPERTY()
	TObjectPtr<USceneComponent> LegL;
	UPROPERTY()
	TObjectPtr<USceneComponent> LegR;
	UPROPERTY()
	TObjectPtr<USceneComponent> ArmL;
	UPROPERTY()
	TObjectPtr<USceneComponent> ArmR;
	UPROPERTY()
	TObjectPtr<USceneComponent> Head;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> EyeParts;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> EyeMids;

	/** 追跡中だけ赤く光る目 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<class UPointLightComponent> EyeLight;

private:
	void AnimateBody(float DeltaSeconds);

	void ApplySpeed();

	TMap<TWeakObjectPtr<const AActor>, float> WaterSources;
	float WaterMult = 1.f;
	float WaterSink = 0.f;
	bool bChasingNow = false;
	float WalkPhase = 0.f;
	bool bWasChasing = false;
	float NextContactTime = 0.f;
	double RecoverUntil = 0.0;
	/** 斬り始めてからの時間（負なら攻撃していない） */
	float AttackTime = -1.f;
	/** 腕の角度（攻撃の動きをなめらかにつなぐ） */
	float SwordArmPitch = 0.f;
	void UpdateAttack(float DeltaSeconds);
};
